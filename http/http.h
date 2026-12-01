/* http.h -- one HTTP GET, for programs on a PicoCalc with a Pico 2 W
 * (picocalc-extras' http/; see its README). Plain HTTP over net/'s TCP:
 * no TLS, so it suits public data such as forecasts, not passwords.
 */
#ifndef PICOCALC_HTTP_H
#define PICOCALC_HTTP_H

#include <stddef.h>
#include <stdint.h>
#include "net.h"

/* GET http://host:port/path (joining Wi-Fi first if need be). On success
   returns the HTTP status (200 and so on) with the body in buf, NUL-ended,
   and its length in *len; on failure returns -1 with why. The whole reply
   must fit in buf, headers too: a body that doesn't is an error, not cut
   short. progress is called while waiting; returning false gives up. */
int http_get(const char *host, uint16_t port, const char *path, char *buf, size_t size,
	     size_t *len, net_progress progress, void *ctx, char *why, size_t why_size);

/* s with anything outside A-Z a-z 0-9 - _ . ~ written as %XX, for a query
   string ("San Diego" -> "San%20Diego"); false if it doesn't fit */
bool http_escape(const char *s, char *out, size_t size);

#endif
