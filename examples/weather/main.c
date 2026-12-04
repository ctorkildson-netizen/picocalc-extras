/* weather -- today's weather and the next three days, anywhere: an example
 * of picocalc-extras' http/ and of the PicoCalc shell's program arguments
 * (shell 1.3 or later, Pico 2 W).
 *
 *     weather                  home, from /weather/weather.cfg
 *     weather paris            anywhere else: a place's name...
 *     weather 95814            ...or a postcode
 *     weather -m san diego     -m for metric (or "units = metric" in the file)
 *
 * /weather/weather.cfg:
 *
 *     place = Sacramento
 *     units = imperial          # or metric
 *
 * Wi-Fi comes from /ntp/ntp.cfg, as for everything in net/. The forecast is
 * from Open-Meteo (open-meteo.com: free, no key needed), over plain HTTP.
 * Esc or Ctrl+Esc quits.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "drivers/picocalc.h"
#include "drivers/keyboard.h"
#include "ff.h"
#include "picocalc_shell.h"
#include "net.h"
#include "http.h"
#define JSMN_STATIC
#include "jsmn.h"

PICOCALC_SHELL_TAKES_ARGS("weather");

volatile bool user_interrupt = false;

#define DEG "\033(0f\033(B"		/* the DEC graphics degree sign */

static char place[96];
static bool metric;

/* ---- the settings file and the shell's arguments ------------------------ */

static bool cfg_value(const char *text, const char *key, char *out, size_t size)
{
	size_t kl = strlen(key);
	for (const char *l = text; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
		while (*l == ' ' || *l == '\t') l++;
		if (strncmp(l, key, kl)) continue;
		const char *v = l + kl;
		while (*v == ' ' || *v == '\t') v++;
		if (*v != '=') continue;
		v++;
		while (*v == ' ' || *v == '\t') v++;
		size_t n = 0;
		while (v[n] && v[n] != '\n' && v[n] != '\r' && v[n] != '#') n++;
		while (n && (v[n - 1] == ' ' || v[n - 1] == '\t')) n--;
		snprintf(out, size, "%.*s", (int)n, v);
		return true;
	}
	return false;
}

static void read_settings(void)
{
	static char text[512];
	FIL f;
	UINT got = 0;
	if (f_open(&f, "/weather/weather.cfg", FA_READ) != FR_OK) return;
	f_read(&f, text, sizeof text - 1, &got);
	f_close(&f);
	text[got] = 0;
	char units[16] = "";
	cfg_value(text, "place", place, sizeof place);
	if (cfg_value(text, "units", units, sizeof units)) metric = (units[0] == 'm' || units[0] == 'M');
}

/* The shell's arguments: -m, and the rest are the place's name. */
static void read_args(void)
{
	static char text[PICOCALC_SHELL_ARGS_SIZE];
	FIL f;
	UINT got = 0;
	if (f_open(&f, PICOCALC_SHELL_ARGS_FILE, FA_READ) != FR_OK) return;	/* not started by the shell */
	f_read(&f, text, sizeof text, &got);
	f_close(&f);
	f_unlink(PICOCALC_SHELL_ARGS_FILE);

	picocalc_shell_args_t args;
	if (!picocalc_shell_args_parse(text, got, "weather", &args) || args.argc == 0) return;
	char typed[96] = "";
	for (int i = 0; i < args.argc; i++) {
		const char *w = picocalc_shell_args_word(&args, i);
		if ((w[0] == '-' || (args.dos && w[0] == '/')) && (w[1] == 'm' || w[1] == 'M') && !w[2]) {
			metric = true;
			continue;
		}
		size_t n = strlen(typed);
		snprintf(typed + n, sizeof typed - n, "%s%s", n ? " " : "", w);
	}
	if (typed[0]) snprintf(place, sizeof place, "%s", typed);
}

/* ---- JSON, by jsmn's tokens --------------------------------------------- */

static char page[8192];
static jsmntok_t tok[400];
static int ntok;

static bool parse(void)
{
	jsmn_parser p;
	jsmn_init(&p);
	ntok = jsmn_parse(&p, page, strlen(page), tok, sizeof tok / sizeof tok[0]);
	return ntok > 0 && tok[0].type == JSMN_OBJECT;
}

/* the token after token i and everything inside it */
static int skip(int i)
{
	int left = 1;
	while (left > 0 && i < ntok) { left += tok[i].size; left--; i++; }
	return i;
}

/* the value of key in the object at token obj, or -1 */
static int key(int obj, const char *name)
{
	if (obj < 0 || tok[obj].type != JSMN_OBJECT) return -1;
	int i = obj + 1;
	for (int k = 0; k < tok[obj].size; k++) {
		int len = tok[i].end - tok[i].start;
		if (tok[i].type == JSMN_STRING && (int)strlen(name) == len && !strncmp(page + tok[i].start, name, (size_t)len))
			return i + 1;
		i = skip(i + 1);
	}
	return -1;
}

/* element n of the array at token arr, or -1 */
static int item(int arr, int n)
{
	if (arr < 0 || tok[arr].type != JSMN_ARRAY || n >= tok[arr].size) return -1;
	int i = arr + 1;
	while (n--) i = skip(i);
	return i;
}

static double num(int t) { return t < 0 ? 0 : strtod(page + tok[t].start, NULL); }

static void str(int t, char *out, size_t size)
{
	if (t < 0) { out[0] = 0; return; }
	snprintf(out, size, "%.*s", tok[t].end - tok[t].start, page + tok[t].start);
}

/* ---- the weather ----------------------------------------------------------- */

/* WMO weather codes, as Open-Meteo gives them */
static const char *sky(int code)
{
	switch (code) {
	case 0: return "Clear";
	case 1: return "Mostly clear";
	case 2: return "Partly cloudy";
	case 3: return "Overcast";
	case 45: case 48: return "Fog";
	case 51: case 53: case 55: return "Drizzle";
	case 56: case 57: return "Freezing drizzle";
	case 61: return "Light rain";
	case 63: return "Rain";
	case 65: return "Heavy rain";
	case 66: case 67: return "Freezing rain";
	case 71: return "Light snow";
	case 73: return "Snow";
	case 75: return "Heavy snow";
	case 77: return "Snow grains";
	case 80: case 81: return "Showers";
	case 82: return "Heavy showers";
	case 85: case 86: return "Snow showers";
	case 95: return "Thunderstorms";
	case 96: case 99: return "Thunder and hail";
	default: return "?";
	}
}

static const char *compass(double deg)
{
	static const char *pt[] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
	return pt[(int)((deg + 22.5) / 45.0) & 7];
}

/* "2026-12-01" -> "Tue" */
static const char *weekday(const char *date)
{
	static const char *name[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
	int y = atoi(date), m = atoi(date + 5), d = atoi(date + 8);
	if (m < 1 || m > 12) return "?";
	if (m < 3) y--;
	return name[(y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7];
}

static bool esc_pressed(void)
{
	if (keyboard_key_available()) {
		int k = keyboard_get_key();
		if (k == KEY_ESC || k == 0x1b) return true;
	}
	return false;
}

static bool waiting(const char *what, void *ctx) { (void)what; (void)ctx; return !esc_pressed(); }

static bool fetch(const char *host, const char *path, char *why, size_t why_size)
{
	size_t len;
	int status = http_get(host, 80, path, page, sizeof page, &len, waiting, NULL, why, why_size);
	if (status < 0) return false;
	if (status != 200) { snprintf(why, why_size, "%s said %d", host, status); return false; }
	if (!parse()) { snprintf(why, why_size, "Couldn't read %s's reply", host); return false; }
	return true;
}

static int run(void)
{
	char why[96];
	static char path[512];
	char q[200];

	printf("Joining Wi-Fi...\n");
	if (!net_join(waiting, NULL, why, sizeof why)) { printf("%s\n", why); return 1; }

	/* where: the place's name, to a latitude and longitude */
	printf("Finding %s...\n", place);
	if (!http_escape(place, q, sizeof q)) { printf("That name is too long.\n"); return 1; }
	snprintf(path, sizeof path, "/v1/search?name=%s&count=1&language=en&format=json", q);
	if (!fetch("geocoding-api.open-meteo.com", path, why, sizeof why)) { printf("%s\n", why); return 1; }
	int hit = item(key(0, "results"), 0);
	if (hit < 0) { printf("Open-Meteo doesn't know \"%s\".\n", place); return 1; }
	char name[64], region[64], country[64], lat[16], lon[16];
	str(key(hit, "name"), name, sizeof name);
	str(key(hit, "admin1"), region, sizeof region);
	str(key(hit, "country"), country, sizeof country);
	str(key(hit, "latitude"), lat, sizeof lat);
	str(key(hit, "longitude"), lon, sizeof lon);

	/* the weather there */
	printf("Asking for the forecast...\n");
	snprintf(path, sizeof path,
		 "/v1/forecast?latitude=%s&longitude=%s"
		 "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m"
		 "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
		 "&timezone=auto&forecast_days=4%s",
		 lat, lon, metric ? "" : "&temperature_unit=fahrenheit&wind_speed_unit=mph");
	if (!fetch("api.open-meteo.com", path, why, sizeof why)) { printf("%s\n", why); return 1; }

	int cur = key(0, "current"), daily = key(0, "daily");
	if (cur < 0 || daily < 0) { printf("The forecast came back empty.\n"); return 1; }
	const char *t = metric ? "C" : "F", *speed = metric ? "km/h" : "mph";

	printf("\033[2J\033[H");
	printf("%s\n", name);
	if (region[0] || country[0]) printf("%s%s%s\n", region, region[0] && country[0] ? ", " : "", country);
	char when[24];
	str(key(cur, "time"), when, sizeof when);
	printf("as of %s\n\n", when[0] ? when + 11 : "now");

	printf("Now  %3.0f" DEG "%s  %s\n", num(key(cur, "temperature_2m")), t, sky((int)num(key(cur, "weather_code"))));
	printf("     feels like %.0f" DEG "%s\n", num(key(cur, "apparent_temperature")), t);
	printf("     humidity %.0f%%\n", num(key(cur, "relative_humidity_2m")));
	printf("     wind %.0f %s %s\n\n", num(key(cur, "wind_speed_10m")), speed, compass(num(key(cur, "wind_direction_10m"))));

	int days = key(daily, "time");
	for (int d = 0; d < 4 && item(days, d) >= 0; d++) {
		char date[16];
		str(item(days, d), date, sizeof date);
		int rain = item(key(daily, "precipitation_probability_max"), d);
		double lo = num(item(key(daily, "temperature_2m_min"), d));
		int pad = 3 - snprintf(NULL, 0, "%.0f", lo);
		printf("%-5s %3.0f" DEG "/%.0f" DEG "%*s  %-16s",
		       d == 0 ? "Today" : weekday(date), num(item(key(daily, "temperature_2m_max"), d)), lo,
		       pad > 0 ? pad : 0, "", sky((int)num(item(key(daily, "weather_code"), d))));
		if (rain >= 0 && tok[rain].type == JSMN_PRIMITIVE && page[tok[rain].start] != 'n')
			printf(" %3.0f%%", num(rain));
		printf("\n");
	}
	printf("\n(weather by Open-Meteo.com)\n");
	return 0;
}

int main(void)
{
	picocalc_init();
	printf("\033[?25l\033[2J\033[Hweather 1.0\n\n");	/* no cursor: nothing here is typed */
	read_settings();
	read_args();
	if (!place[0]) {
		printf("Where? Type, for example,\n\n    weather sacramento\n\n"
		       "or put your home in\n/weather/weather.cfg:\n\n    place = Sacramento\n");
	} else {
		run();
	}
	printf("\nEsc: quit");
	while (!esc_pressed()) sleep_ms(10);
	net_leave();
	picocalc_shell_exit();
	for (;;) sleep_ms(1000);
}
