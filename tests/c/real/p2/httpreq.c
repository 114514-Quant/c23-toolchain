/* httpreq.c - driver: parse HTTP requests, decode targets, split queries.
 *
 * Covers a well-formed GET with headers, a POST with a body separator,
 * percent-decoding of the path, query parameter splitting, and the
 * error paths (bad method, bad version, bad header, too many headers).
 */
#include <stdio.h>
#include <string.h>

#include "aux/http.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.text lang.std.c11-mode lang.decl.struct lang.decl.enum lang.decl.array-declarator lang.stmt.while lang.expr.pointer-arith lang.func.recursion
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/http.c

static const char kReq1[] =
    "GET /search?q=hello%20world&lang=en&page=2 HTTP/1.1\r\n"
    "Host: example.com\r\n"
    "User-Agent: demo/1.0\r\n"
    "Accept: text/html\r\n"
    "\r\n";

static const char kReq2[] =
    "POST /api/items HTTP/1.0\r\n"
    "Content-Length: 5\r\n"
    "\r\n"
    "hello";

static void print_req(const char *tag, const char *buf, size_t len) {
  struct http_req r;
  int rc = http_parse(buf, len, &r);
  printf("%s: rc=%d", tag, rc);
  if (rc != 0) {
    printf(" err=%d at=%u\n", r.err, (unsigned)r.err_pos);
    return;
  }
  printf(" %.*s %.*s %.*s hdrs=%d\n", (int)r.method.len, buf + r.method.begin,
         (int)r.path.len, buf + r.path.begin, (int)r.version.len,
         buf + r.version.begin, r.nheaders);
  for (int i = 0; i < r.nheaders; i++)
    printf("  %.*s: %.*s\n", (int)r.headers[i].name.len,
           buf + r.headers[i].name.begin, (int)r.headers[i].value.len,
           buf + r.headers[i].value.begin);
}

static void print_params(const char *q, size_t q_len) {
  struct http_kv kv[8];
  char dec[64];
  size_t err_off;
  int n = http_query_params(q, q_len, kv, 8);
  printf("params=%d\n", n);
  for (int i = 0; i < n; i++) {
    long dl = http_percent_decode(q + kv[i].vbegin, kv[i].vlen, dec,
                                  sizeof dec, &err_off);
    if (dl < 0)
      printf("  %.*s = <bad escape at %u>\n", (int)kv[i].klen,
             q + kv[i].kbegin, (unsigned)err_off);
    else
      printf("  %.*s = %.*s\n", (int)kv[i].klen, q + kv[i].kbegin, (int)dl,
             dec);
  }
}

int main(void) {
  print_req("req1", kReq1, sizeof kReq1 - 1);
  {
    struct http_req r;
    http_parse(kReq1, sizeof kReq1 - 1, &r);
    print_params(kReq1 + r.query.begin, r.query.len);
  }
  print_req("req2", kReq2, sizeof kReq2 - 1);

  /* percent decoding: valid, invalid, and truncated escapes */
  {
    char out[32];
    size_t off;
    long n = http_percent_decode("a%2qb%zz", 8, out, sizeof out, &off);
    printf("decode bad: n=%ld off=%u\n", n, (unsigned)off);
    n = http_percent_decode("%2", 2, out, sizeof out, &off);
    printf("decode short: n=%ld off=%u\n", n, (unsigned)off);
    n = http_percent_decode("100%25", 6, out, sizeof out, &off);
    printf("decode ok: n=%ld out=%.*s\n", n, (int)n, out);
  }

  /* error paths */
  {
    struct http_req r;
    static const char bad_method[] = "GE\x01 /x HTTP/1.1\r\n\r\n";
    static const char bad_ver[] = "GET /x HTTP/9.9\r\n\r\n";
    static const char bad_hdr[] = "GET /x HTTP/1.1\r\nnocolon\r\n\r\n";
    static const char many[] = "GET /x HTTP/1.1\r\na: 1\r\nb: 2\r\nc: 3\r\n"
                               "d: 4\r\ne: 5\r\nf: 6\r\ng: 7\r\nh: 8\r\n"
                               "i: 9\r\nj: 10\r\nk: 11\r\nl: 12\r\nm: 13\r\n"
                               "n: 14\r\no: 15\r\np: 16\r\nq: 17\r\n\r\n";
    http_parse(bad_method, sizeof bad_method - 1, &r);
    printf("bad method: err=%d at=%u\n", r.err, (unsigned)r.err_pos);
    http_parse(bad_ver, sizeof bad_ver - 1, &r);
    printf("bad version: err=%d at=%u\n", r.err, (unsigned)r.err_pos);
    http_parse(bad_hdr, sizeof bad_hdr - 1, &r);
    printf("bad header: err=%d at=%u\n", r.err, (unsigned)r.err_pos);
    http_parse(many, sizeof many - 1, &r);
    printf("too many: err=%d at=%u\n", r.err, (unsigned)r.err_pos);
  }
  return 0;
}
