/* http.c - HTTP/1.1 request parser with percent decoding. */
#include "http.h"

#include <string.h>

static int is_tchar(char c) {
  const char *extra = "!#$%&'*+-.^_`|~";
  if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z'))
    return 1;
  return strchr(extra, c) != NULL && c != '\0';
}

static int hex_val(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

long http_percent_decode(const char *src, size_t src_len, char *dst,
                         size_t dst_cap, size_t *err_off) {
  size_t o = 0;
  *err_off = 0;
  for (size_t i = 0; i < src_len; i++) {
    if (src[i] != '%') {
      if (o < dst_cap)
        dst[o] = src[i];
      o++;
      continue;
    }
    if (i + 2 >= src_len || hex_val(src[i + 1]) < 0 ||
        hex_val(src[i + 2]) < 0) {
      *err_off = i;
      return -1;
    }
    if (o < dst_cap)
      dst[o] = (char)(hex_val(src[i + 1]) << 4 | hex_val(src[i + 2]));
    o++;
    i += 2;
  }
  if (o < dst_cap)
    dst[o] = '\0';
  return (long)o;
}

static void slice_set(struct http_slice *s, size_t begin, size_t len) {
  s->begin = begin;
  s->len = len;
}

/* Parse "Name: value" at buf[*pos]; advances past the line. */
static int parse_header(const char *buf, size_t len, size_t *pos,
                        struct http_header *h) {
  size_t i = *pos, name_end, val_begin;
  while (i < len && is_tchar(buf[i]))
    i++;
  name_end = i;
  if (name_end == *pos || i >= len || buf[i] != ':')
    return 0;
  i++;                                  /* skip ':' */
  while (i < len && buf[i] == ' ')
    i++;                                /* single-space strip */
  val_begin = i;
  while (i < len && buf[i] != '\n')
    i++;
  if (i >= len)
    return 0;
  {
    size_t val_end = i;                 /* at LF */
    if (val_end > val_begin && buf[val_end - 1] == '\r')
      val_end--;                        /* strip CR before LF */
    slice_set(&h->name, *pos, name_end - *pos);
    slice_set(&h->value, val_begin, val_end - val_begin);
  }
  *pos = i + 1;                         /* past the LF */
  return 1;
}

int http_parse(const char *buf, size_t len, struct http_req *r) {
  size_t i = 0, sp1, sp2;
  memset(r, 0, sizeof *r);

  /* method: one or more tchars up to SP */
  while (i < len && is_tchar(buf[i]))
    i++;
  if (i == 0 || i >= len || buf[i] != ' ') {
    r->err = HTTP_E_BAD_METHOD;
    r->err_pos = i;
    return -1;
  }
  slice_set(&r->method, 0, i);
  sp1 = i;
  i++;                                  /* skip SP */

  /* target: up to the next SP */
  r->target.begin = i;
  while (i < len && buf[i] != ' ')
    i++;
  if (i == r->target.begin || i >= len) {
    r->err = HTTP_E_BAD_TARGET;
    r->err_pos = i;
    return -1;
  }
  r->target.len = i - r->target.begin;
  sp2 = i;
  i++;                                  /* skip SP */

  /* version: HTTP/1.x */
  if (len - i < 8 || strncmp(buf + i, "HTTP/1.", 7) != 0 ||
      (buf[i + 7] != '0' && buf[i + 7] != '1')) {
    r->err = HTTP_E_BAD_VERSION;
    r->err_pos = i;
    return -1;
  }
  slice_set(&r->version, i, 8);
  i += 8;

  /* split target into path and query */
  {
    size_t q = r->target.begin;
    while (q < r->target.begin + r->target.len && buf[q] != '?')
      q++;
    slice_set(&r->path, r->target.begin, q - r->target.begin);
    if (q < r->target.begin + r->target.len)
      slice_set(&r->query, q + 1,
                r->target.begin + r->target.len - q - 1);
  }

  /* skip CRLF / LF after the request line */
  if (i < len && buf[i] == '\r')
    i++;
  if (i < len && buf[i] == '\n')
    i++;

  /* headers until blank line or end */
  while (i < len && buf[i] != '\n' && !(buf[i] == '\r' &&
                                        i + 1 < len && buf[i + 1] == '\n')) {
    if (r->nheaders >= HTTP_MAX_HEADERS) {
      r->err = HTTP_E_TOO_MANY;
      r->err_pos = i;
      return -1;
    }
    if (!parse_header(buf, len, &i, &r->headers[r->nheaders])) {
      r->err = HTTP_E_BAD_HEADER;
      r->err_pos = i;
      return -1;
    }
    r->nheaders++;
  }
  (void)sp1;
  (void)sp2;
  return 0;
}

int http_query_params(const char *q, size_t q_len, struct http_kv *out,
                      int out_cap) {
  int n = 0;
  size_t i = 0;
  while (i < q_len) {
    size_t kbegin = i, kend, vbegin, vend;
    while (i < q_len && q[i] != '=' && q[i] != '&')
      i++;
    kend = i;
    if (i < q_len && q[i] == '=') {
      i++;
      vbegin = i;
      while (i < q_len && q[i] != '&')
        i++;
      vend = i;
    } else {
      vbegin = vend = i;                /* key with empty value */
    }
    if (kend == kbegin)
      return -1;                        /* empty key */
    if (n < out_cap) {
      out[n].kbegin = kbegin;
      out[n].klen = kend - kbegin;
      out[n].vbegin = vbegin;
      out[n].vlen = vend - vbegin;
    }
    n++;
    if (i < q_len)
      i++;                              /* skip '&' */
  }
  return n;
}
