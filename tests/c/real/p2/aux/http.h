/* http.h - incremental HTTP/1.1 request-line and header parser.
 *
 * Parses a request buffer in place: method, target (with percent
 * decoding and query-string splitting), version, and headers.  All
 * returned slices point into the input; nothing is copied.  Errors
 * carry the byte offset where parsing stopped.
 */
#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#include <stdint.h>

enum {
  HTTP_MAX_HEADERS = 16,
  HTTP_MAX_ERR = 96,
};

enum http_err {
  HTTP_OK = 0,
  HTTP_E_BAD_METHOD = -1,      /* unknown method token */
  HTTP_E_BAD_TARGET = -2,      /* missing or malformed request target */
  HTTP_E_BAD_VERSION = -3,     /* not HTTP/1.x */
  HTTP_E_BAD_HEADER = -4,      /* malformed header line */
  HTTP_E_TOO_MANY = -5,        /* header table full */
};

struct http_kv {
  size_t kbegin, klen, vbegin, vlen;
};

struct http_slice {
  size_t begin, len;
};

struct http_header {
  struct http_slice name, value;
};

struct http_req {
  struct http_slice method, target, path, query, version;
  struct http_header headers[HTTP_MAX_HEADERS];
  int nheaders;
  int err;                     /* enum http_err, 0 when ok */
  size_t err_pos;              /* byte offset of the failure */
};

/* Percent-decode src into dst (dst_cap bytes).  Returns decoded length,
 * or -1 on a bad escape, with *err_off at the offending '%'. */
long http_percent_decode(const char *src, size_t src_len, char *dst,
                         size_t dst_cap, size_t *err_off);

/* Parse one request (request line + headers, blank line optional). */
int http_parse(const char *buf, size_t len, struct http_req *r);

/* Split a query string into raw (still percent-encoded) key/value
 * slices; returns the number found or -1 on a malformed pair. */
int http_query_params(const char *q, size_t q_len, struct http_kv *out,
                      int out_cap);

#endif
