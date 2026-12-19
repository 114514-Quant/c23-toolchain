/* strtool.c - string builder and tokenizer implementation. */
#include "strtool.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void sbuf_init(struct sbuf *b) {
  b->buf[0] = '\0';
  b->len = 0;
  b->cap = SBUF_MAX;
}

void sbuf_free(struct sbuf *b) {
  b->buf[0] = '\0';
  b->len = 0;
}

size_t sbuf_len(const struct sbuf *b) { return b->len; }

int sbuf_append(struct sbuf *b, const char *s) {
  size_t n = strlen(s);
  if (b->len + n >= b->cap)
    return -1;
  memcpy(b->buf + b->len, s, n);
  b->len += n;
  b->buf[b->len] = '\0';
  return 0;
}

/* vsnprintf-based formatted append; the toolkit never prints floats. */
int sbuf_appendf(struct sbuf *b, const char *fmt, ...) {
  char tmp[SBUF_MAX];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  if (n < 0 || (size_t)n >= sizeof tmp)
    return -1;
  return sbuf_append(b, tmp);
}

void tok_init(struct tok *t, const char *text, const char *seps) {
  t->p = text;
  t->seps = seps;
  t->begin = 0;
  t->len = 0;
}

static int is_sep(const struct tok *t, char c) {
  return c != '\0' && strchr(t->seps, c) != NULL;
}

int tok_next(struct tok *t) {
  while (*t->p && is_sep(t, *t->p))
    t->p++;
  if (!*t->p)
    return 0;
  t->begin = t->p;
  while (*t->p && !is_sep(t, *t->p))
    t->p++;
  t->len = (size_t)(t->p - t->begin);
  return 1;
}

enum tok_kind tok_kind(const struct tok *t) {
  if (t->len == 0)
    return TK_OTHER;
  int digits = 1;
  for (size_t i = 0; i < t->len; i++)
    if (t->begin[i] < '0' || t->begin[i] > '9')
      digits = 0;
  if (digits)
    return TK_NUM;
  int alpha = 1;
  for (size_t i = 0; i < t->len; i++) {
    char c = t->begin[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) {
      alpha = 0;
      break;
    }
  }
  return alpha ? TK_WORD : TK_OTHER;
}
