/* strtool.h - fixed-capacity string builder and tokenizer (gnu11). */
#ifndef STRTOOL_H
#define STRTOOL_H

#include <stddef.h>

enum { SBUF_MAX = 64 };

enum tok_kind { TK_WORD = 0, TK_NUM, TK_OTHER, TK_KIND_COUNT };

struct sbuf {
  char buf[SBUF_MAX];
  size_t len;
  size_t cap;
};

struct tok {
  const char *p;               /* cursor */
  const char *seps;            /* separator set */
  const char *begin;           /* current token */
  size_t len;                  /* current token length */
};

/* All append functions return 0 on success, -1 when the text would
 * overflow the fixed buffer (nothing is written in that case). */
int sbuf_append(struct sbuf *b, const char *s);
int sbuf_appendf(struct sbuf *b, const char *fmt, ...);
size_t sbuf_len(const struct sbuf *b);
void sbuf_init(struct sbuf *b);
void sbuf_free(struct sbuf *b);

void tok_init(struct tok *t, const char *text, const char *seps);
int tok_next(struct tok *t);   /* 1 while a token was found */
enum tok_kind tok_kind(const struct tok *t);

#endif
