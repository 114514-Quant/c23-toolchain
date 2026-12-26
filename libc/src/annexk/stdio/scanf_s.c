/* scanf_s.c -- C23 Annex K formatted input (K.3.5.3.2, K.3.5.3.3-K.3.5.3.8)
 * and gets_s (K.3.5.4.1).
 *
 * The entry points run the shared scanning core in strict mode
 * (__c23_vscan_s): any null receiving pointer is a runtime-constraint
 * violation, and the c, s and [ conversions take a pair of arguments
 * (pointer, rsize_t size) unless assignment-suppressed.  A receiving object
 * too small for the converted input (including the trailing null) is a
 * matching failure, not a violation.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdint.h>               /* RSIZE_MAX (bits/annexk_rsize_max.h) */
#include <stdarg.h>
#include <stdio.h>

#include "annexk_impl.h"        /* __c23_vscan_s */
#include "../../internal/stdio_impl.h"

/* ---- input sources (same contracts as the scanf core's static helpers) -- */

typedef struct {
  const char *p;
} kstrsrc;

static int kstr_get(void *ctx) {
  kstrsrc *s = ctx;
  if ((unsigned char)*s->p == 0)
    return -1;
  return (unsigned char)*s->p++;
}

static void kstr_unget(int c, void *ctx) {
  kstrsrc *s = ctx;
  if (c >= 0)
    s->p--;
}

static int kfile_get(void *ctx) {
  return __c23_fgetc((FILE *)ctx);
}

static void kfile_unget(int c, void *ctx) {
  if (c >= 0)
    __c23_fungetc(c, (FILE *)ctx);
}

/* ---- narrow formatted input --------------------------------------------- */

int vfscanf_s(FILE *restrict stream, const char *restrict format, va_list arg) {
  if (stream == NULL || format == NULL) {
    __c23_constraint_violation("vfscanf_s: null stream or format", NULL, EINVAL);
    return EOF;
  }
  return __c23_vscan_s(kfile_get, kfile_unget, stream, format, arg);
}

int fscanf_s(FILE *restrict stream, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vfscanf_s(stream, format, ap);
  va_end(ap);
  return r;
}

int vscanf_s(const char *restrict format, va_list arg) {
  return vfscanf_s(stdin, format, arg);
}

int scanf_s(const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vscanf_s(format, ap);
  va_end(ap);
  return r;
}

int vsscanf_s(const char *restrict s, const char *restrict format,
              va_list arg) {
  kstrsrc src;
  if (s == NULL || format == NULL) {
    __c23_constraint_violation("vsscanf_s: null string or format", NULL, EINVAL);
    return EOF;
  }
  src.p = s;
  return __c23_vscan_s(kstr_get, kstr_unget, &src, format, arg);
}

int sscanf_s(const char *restrict s, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vsscanf_s(s, format, ap);
  va_end(ap);
  return r;
}

/* ---- gets_s (K.3.5.4.1) -------------------------------------------------- */

char *gets_s(char *s, rsize_t n) {
  int c, i = 0;
  if (s == NULL || n == 0 || n > RSIZE_MAX) {
    if (s != NULL && n > 0 && n < RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("gets_s: invalid argument", NULL, EINVAL);
    return NULL;
  }
  for (;;) {
    c = __c23_fgetc(stdin);
    if (c == EOF)
      break;
    if (c == '\n')
      break;
    if (i < (int)n - 1)
      s[i++] = (char)c;
    else {
      /* line longer than n-1 characters: runtime-constraint violation */
      __c23_constraint_violation("gets_s: line too long", NULL, EINVAL);
      s[0] = '\0';
      /* read and discard until newline or EOF */
      while (c != '\n' && c != EOF)
        c = __c23_fgetc(stdin);
      return NULL;
    }
  }
  if (c == EOF && i == 0) {
    s[0] = '\0';
    return NULL; /* EOF with no characters read */
  }
  s[i] = '\0';
  return s;
}
