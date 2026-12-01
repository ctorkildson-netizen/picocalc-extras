# http

One HTTP GET, for a program on a PicoCalc with a Pico 2 W: connect, ask for
a page, and get the reply's body back in a buffer. It goes over
[net/](../net/)'s TCP, so Wi-Fi comes from `/ntp/ntp.cfg` like everything
else there.

```c
static char page[8192];
size_t len;
char why[96];
int status = http_get("api.open-meteo.com", 80, "/v1/forecast?latitude=38.58&longitude=-121.49&current=temperature_2m",
                      page, sizeof page, &len, NULL, NULL, why, sizeof why);
if (status == 200) { /* page holds the body, len bytes, NUL-ended */ }
else if (status < 0) printf("%s\n", why);
```

`http_escape()` makes a word safe for a query string (`San Diego` becomes
`San%20Diego`).

## What it is and isn't

- **Plain HTTP, no TLS.** Fine for public data (forecasts, time, news
  headlines); don't send passwords with it. For anything private, use
  [ssh/](../ssh/).
- **HTTP/1.0, one request per connection.** The server hangs up when it's
  done, so there's no chunked encoding to undo.
- **The whole reply in one buffer**, headers included. A reply that doesn't
  fit is an error, not cut short: size the buffer for the biggest page you
  expect.
- It waits until the reply is in (up to 20 seconds of silence), calling the
  progress function as it goes; returning `false` from that gives up.

The example that uses it is [examples/weather](../examples/weather/).
