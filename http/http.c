/* http.c -- one HTTP GET (see http.h). HTTP/1.0 with Connection: close,
 * so the reply is never chunked and ends when the server hangs up. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "http.h"

#define TIMEOUT_MS 20000

int http_get(const char *host, uint16_t port, const char *path, char *buf, size_t size,
	     size_t *len, net_progress progress, void *ctx, char *why, size_t why_size)
{
	*len = 0;
	if (size < 64) { snprintf(why, why_size, "Buffer too small"); return -1; }
	net_conn *c = net_dial(host, port, progress, ctx, why, why_size);
	if (!c) return -1;

	int n = snprintf(buf, size, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: PicoCalc\r\n"
			 "Accept: */*\r\nConnection: close\r\n\r\n", path, host);
	if (n < 0 || (size_t)n >= size || !net_conn_write(c, (const uint8_t *)buf, (size_t)n)) {
		net_conn_close(c);
		snprintf(why, why_size, "Couldn't send the request");
		return -1;
	}

	/* read until the server hangs up and nothing's left */
	size_t got = 0;
	uint32_t last = to_ms_since_boot(get_absolute_time());
	for (;;) {
		size_t r = net_conn_read(c, (uint8_t *)buf + got, size - 1 - got);
		uint32_t now = to_ms_since_boot(get_absolute_time());
		if (r) { got += r; last = now; }
		if (got == size - 1 && net_conn_waiting(c)) {
			net_conn_close(c);
			snprintf(why, why_size, "Reply too big (more than %u bytes)", (unsigned)size);
			return -1;
		}
		if (!r && !net_conn_waiting(c) && net_conn_closed_by_host(c)) break;
		if (now - last > TIMEOUT_MS) {
			net_conn_close(c);
			snprintf(why, why_size, "No reply from %s", host);
			return -1;
		}
		if (progress && !progress("Waiting for the reply", ctx)) {
			net_conn_close(c);
			snprintf(why, why_size, "Stopped");
			return -1;
		}
		if (!r) sleep_ms(2);
	}
	net_conn_close(c);
	buf[got] = 0;

	/* "HTTP/1.1 200 OK", then the headers, then a blank line */
	int status = 0;
	if (strncmp(buf, "HTTP/", 5) || !strchr(buf, ' ') || (status = atoi(strchr(buf, ' ') + 1)) < 100) {
		snprintf(why, why_size, "Not an HTTP reply");
		return -1;
	}
	char *body = strstr(buf, "\r\n\r\n");
	if (!body) { snprintf(why, why_size, "Reply cut short"); return -1; }
	body += 4;
	*len = got - (size_t)(body - buf);
	memmove(buf, body, *len + 1);
	return status;
}

bool http_escape(const char *s, char *out, size_t size)
{
	static const char hex[] = "0123456789ABCDEF";
	size_t o = 0;
	for (; *s; s++) {
		unsigned char ch = (unsigned char)*s;
		bool plain = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
			     ch == '-' || ch == '_' || ch == '.' || ch == '~';
		if (o + (plain ? 1 : 3) >= size) return false;
		if (plain) out[o++] = (char)ch;
		else { out[o++] = '%'; out[o++] = hex[ch >> 4]; out[o++] = hex[ch & 15]; }
	}
	out[o] = 0;
	return true;
}
