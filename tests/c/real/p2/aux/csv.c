/* csv.c - CSV line parser: quotes, escaped quotes, CRLF stripping. */
#include "csv.h"

#include <string.h>

int csv_parse_line(struct csv_parser *p, const char *line, char *buf,
                   size_t bufsz, struct csv_field *fields) {
  size_t used = 0;             /* bytes of buf in use */
  size_t col = 0;              /* input column, for diagnostics */
  int nfields = 0;
  char *dst = buf;

  p->state = CSV_ST_FIELD_START;
  p->err_col = 0;

  for (const char *src = line;; src++, col++) {
    char c = *src;

    /* End of line: strip one trailing CR (CRLF or bare CR). */
    if (c == '\0' || c == '\n' || c == '\r') {
      if (p->state == CSV_ST_QUOTED) {
        p->err_col = col;
        p->state = CSV_ST_QUOTED;
        return -3;              /* quote never closed */
      }
      if (p->state == CSV_ST_FIELD_START && nfields == 0)
        return 0;               /* empty line: zero fields */
      /* Close the current field. */
      fields[nfields].begin = buf + (size_t)(dst - buf) - used;
      fields[nfields].len = used;
      nfields++;
      return nfields;
    }

    switch (p->state) {
    case CSV_ST_FIELD_START:
      if (c == '"') {
        p->state = CSV_ST_QUOTED;
        used = 0;
        continue;
      }
      if (c == ',') {           /* empty first field */
        if (nfields >= CSV_MAX_FIELDS)
          return -2;
        fields[nfields].begin = dst;
        fields[nfields].len = 0;
        nfields++;
        continue;               /* stay in FIELD_START */
      }
      p->state = CSV_ST_UNQUOTED;
      used = 0;
      /* fall through into UNQUOTED handling */
      __attribute__((fallthrough));
    case CSV_ST_UNQUOTED:
      if (c == '"') {
        p->err_col = col;
        return -4;              /* quote not at field start */
      }
      if (c == ',') {
        if (nfields >= CSV_MAX_FIELDS)
          return -2;
        fields[nfields].begin = dst - used;
        fields[nfields].len = used;
        nfields++;
        p->state = CSV_ST_FIELD_START;
        used = 0;
        continue;
      }
      if (used + 1 > bufsz) {
        p->err_col = col;
        return -1;
      }
      *dst++ = c;
      used++;
      break;

    case CSV_ST_QUOTED:
      if (c == '"') {
        p->state = CSV_ST_QUOTE_IN_QUOTED;
        break;
      }
      if (used + 1 > bufsz) {
        p->err_col = col;
        return -1;
      }
      *dst++ = c;
      used++;
      break;

    case CSV_ST_QUOTE_IN_QUOTED:
      if (c == '"') {           /* escaped quote: emit one " */
        if (used + 1 > bufsz) {
          p->err_col = col;
          return -1;
        }
        *dst++ = '"';
        used++;
        p->state = CSV_ST_QUOTED;
        break;
      }
      if (c == ',') {
        if (nfields >= CSV_MAX_FIELDS)
          return -2;
        fields[nfields].begin = dst - used;
        fields[nfields].len = used;
        nfields++;
        p->state = CSV_ST_FIELD_START;
        used = 0;
        break;
      }
      p->state = CSV_ST_AFTER_QUOTE;
      __attribute__((fallthrough));
    case CSV_ST_AFTER_QUOTE:
      p->err_col = col;         /* junk after closing quote */
      return -4;

    default:
      return -4;
    }
  }
}

int csv_field_llong(const struct csv_field *f, long long *out) {
  long long v = 0;
  int neg = 0, digits = 0;
  const char *s = f->begin;
  size_t n = f->len, i = 0;

  if (n && (*s == '-' || *s == '+')) {
    neg = *s == '-';
    s++;
    n--;
  }
  for (; i < n; i++) {
    if (s[i] < '0' || s[i] > '9')
      return -1;                /* garbage character */
    digits++;
    if (v > (9223372036854775807LL - (s[i] - '0')) / 10)
      return -2;                /* overflow */
    v = v * 10 + (s[i] - '0');
  }
  if (!digits)
    return -1;                  /* empty or sign-only field */
  *out = neg ? -v : v;
  return 0;
}
