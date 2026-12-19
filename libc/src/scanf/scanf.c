/* scanf family — <stdio.h> formatted input (ISO/IEC 9899:2024 §7.21.6).
 *
 * Implements the scanning core __c23_vscan (contract in the LOCKED
 * libc/src/internal/stdio_impl.h: get(ctx) yields the next byte or EOF,
 * unget(c, ctx) pushes one byte back) shared by all scanf variants, the six
 * narrow entry points scanf/fscanf/sscanf/vscanf/vfscanf/vsscanf, and
 * swscanf (the wide-string variant needed by tests/c/libc/scanf; it converts
 * its wide format and input to UTF-8 and reuses the narrow core — the only
 * locale is "C", UTF-8, so the conversion is exact for valid input).
 *
 * Conversions: d i u o x X b (C23) a A e E f F g G s [ c p n %% with the
 * length modifiers hh h l ll j z t L and the wide forms %ls %lc %l[.
 *
 * Numeric fields are parsed incrementally, so at most a couple of characters
 * ever have to be pushed back into the input. Floating point keeps the
 * decimal mantissa (up to 19 digits) exactly in a 64-bit integer and scales
 * in long double (x87 80-bit, 64-bit mantissa): 10^k = 5^k * 2^k with 5^k
 * exact for k <= 27, so short decimal literals are converted with at most
 * one rounding before the final (double) conversion. Hex literals are exact
 * power-of-two scalings.
 */
#include "../internal/annexk.h" /* __c23_constraint_violation (Annex K strict mode; include first so RSIZE_MAX is defined) */
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

#include "../annexk/stdio/annexk_impl.h" /* __c23_vscan_s contract */
#include "../internal/stdio_impl.h"

/* ------------------------------------------------------------------ */
/* character helpers                                                    */
/* ------------------------------------------------------------------ */

static int is_ws(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static int is_dig(int c) { return c >= '0' && c <= '9'; }
static int is_xdig(int c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}
static int xval(int c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}
static int lc(int c) { return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c; }

/* ------------------------------------------------------------------ */
/* input source: the callback pair from the internal contract plus a    */
/* local pushback stack so the core can hold back a few characters      */
/* ------------------------------------------------------------------ */

#define MAXBACK 32

typedef struct {
  int (*get)(void *ctx);
  void (*unget)(int c, void *ctx);
  void *ctx;
  int nback;
  int back[MAXBACK];
  long nread; /* net characters consumed (for %n) */
  int strict; /* Annex K mode: null store pointers are runtime-constraint
                 violations; c/s/[ consume an rsize_t size argument */
} scanner;

static int sc_get(scanner *s) {
  int c;
  if (s->nback > 0)
    c = s->back[--s->nback];
  else
    c = s->get(s->ctx);
  if (c != EOF)
    s->nread++;
  return c;
}

static void sc_push(scanner *s, int c) {
  if (c == EOF)
    return;
  if (s->nback < MAXBACK) {
    s->back[s->nback++] = c;
    s->nread--;
  }
}

/* hand every held-back character back to the input stream, in order */
static void sc_flush(scanner *s) {
  int i;
  for (i = 0; i < s->nback; i++)
    s->unget(s->back[i], s->ctx);
  s->nback = 0;
}

/* ------------------------------------------------------------------ */
/* integer conversion (incremental; base 0 = %i auto-detect)            */
/* ------------------------------------------------------------------ */

static int conv_int(scanner *s, size_t width, int base, int *negp,
                    unsigned long long *valp) {
  int c, b = base, any = 0, ovf = 0, neg = 0;
  unsigned long long acc = 0;
  size_t used = 0;

  do
    c = sc_get(s);
  while (c != EOF && is_ws(c));
  if (c == EOF)
    return -1;
  if ((c == '+' || c == '-') && (!width || used < width)) {
    neg = (c == '-');
    c = sc_get(s);
    if (c == EOF)
      return 0; /* sign with no digits: no conversion */
    used++;
  }
  /* 0x / 0b prefix: consumed only when a valid digit follows it */
  if (c == '0' && (b == 0 || b == 16 || b == 2) &&
      (!width || used + 2 < width)) {
    int c2 = sc_get(s);
    if (c2 != EOF && (b == 0 || b == 16) && (c2 == 'x' || c2 == 'X')) {
      int c3 = sc_get(s);
      if (c3 != EOF && xval(c3) >= 0) {
        b = 16;
        used += 2;
        c = c3;
      } else {
        if (c3 != EOF)
          sc_push(s, c3);
        sc_push(s, c2);
      }
    } else if (c2 != EOF && (b == 0 || b == 2) && (c2 == 'b' || c2 == 'B')) {
      int c3 = sc_get(s);
      if (c3 == '0' || c3 == '1') {
        b = 2;
        used += 2;
        c = c3;
      } else {
        if (c3 != EOF)
          sc_push(s, c3);
        sc_push(s, c2);
      }
    } else {
      if (c2 != EOF && b == 0 && c2 >= '0' && c2 <= '7')
        b = 8; /* leading 0 with an octal digit to follow */
      if (c2 != EOF)
        sc_push(s, c2);
    }
  }
  if (b == 0)
    b = 10; /* no prefix detected: plain decimal */
  while (c != EOF && (!width || used < width)) {
    int d = xval(c);
    if (d < 0 || d >= b)
      break;
    if (acc > (ULLONG_MAX - (unsigned long long)d) / (unsigned long long)b)
      ovf = 1;
    else
      acc = acc * (unsigned long long)b + (unsigned long long)d;
    any = 1;
    used++;
    c = sc_get(s);
  }
  if (c != EOF)
    sc_push(s, c);
  if (!any)
    return 0;
  *valp = ovf ? ULLONG_MAX : acc;
  *negp = neg;
  return 1;
}

/* ------------------------------------------------------------------ */
/* floating conversion                                                  */
/* ------------------------------------------------------------------ */

/* 5^k, exact in 64 bits for k <= 27 (5^27 ~ 7.45e18 < 2^64) */
static unsigned long long pow5u(unsigned k) {
  unsigned long long p = 1;
  while (k-- > 0)
    p *= 5ULL;
  return p;
}

/* value = m * 10^e10 in long double, rounded once on the way to double */
static double scale_dec(unsigned long long m, long e10) {
  long double v = (long double)m;
  while (e10 > 0) {
    long step = e10 > 27 ? 27 : e10, i;
    v *= (long double)pow5u((unsigned)step);
    for (i = 0; i < step; i++)
      v *= 2.0L;
    e10 -= step;
  }
  while (e10 < 0) {
    long step = -e10 > 27 ? 27 : -e10, i;
    for (i = 0; i < step; i++)
      v /= 2.0L;
    v /= (long double)pow5u((unsigned)step);
    e10 += step;
  }
  return (double)v;
}

/* value = m * 2^e2 (hex literals): exact scaling in long double */
static double scale_bin(unsigned long long m, long e2) {
  long double v = (long double)m;
  while (e2 > 0) {
    long step = e2 > 1024 ? 1024 : e2, i;
    for (i = 0; i < step; i++)
      v *= 2.0L;
    e2 -= step;
  }
  while (e2 < 0) {
    long step = -e2 > 1024 ? 1024 : -e2, i;
    for (i = 0; i < step; i++)
      v /= 2.0L;
    e2 += step;
  }
  return (double)v;
}

/* Parse a collected numeric field (no sign; the caller handled it).
 * Returns 1 and sets *outp/*usedp, or 0 when the field has no digits. */
static int parse_float_buf(const char *b, size_t n, size_t *usedp,
                           double *outp) {
  size_t i = 0;
  int ndig = 0, sticky = 0, ishex = 0;
  unsigned long long m = 0;
  long e10 = 0, e2 = 0;

  *usedp = 0;
  *outp = 0.0;
  if (n == 0)
    return 0;
  if (b[0] == '0' && n > 1 && (b[1] == 'x' || b[1] == 'X')) {
    ishex = 1;
    i = 2;
    for (; i < n; i++) {
      int d = xval(b[i]);
      if (d < 0)
        break;
      if (ndig < 16) {
        m = (m << 4) | (unsigned long long)d;
        ndig++;
      } else {
        sticky |= (d != 0);
      }
    }
    if (i < n && b[i] == '.') {
      i++;
      for (; i < n; i++) {
        int d = xval(b[i]);
        if (d < 0)
          break;
        if (ndig < 16) {
          m = (m << 4) | (unsigned long long)d;
          ndig++;
          e2 -= 4;
        } else {
          e2 -= 4;
          sticky |= (d != 0);
        }
      }
    }
    if (i < n && (b[i] == 'p' || b[i] == 'P')) {
      size_t j = i + 1;
      int esign = 0, any = 0;
      long ev = 0;
      if (j < n && (b[j] == '+' || b[j] == '-')) {
        esign = (b[j] == '-');
        j++;
      }
      while (j < n && is_dig(b[j])) {
        ev = ev * 10 + (b[j] - '0');
        if (ev > 20000)
          ev = 20000;
        j++;
        any = 1;
      }
      if (any) {
        e2 += esign ? -ev : ev;
        i = j;
      }
    }
    if (ndig == 0) {
      /* "0x" with no hex digit: the value is the leading 0 */
      *outp = 0.0;
      *usedp = 1;
      return 1;
    }
  } else {
    for (; i < n; i++) {
      if (!is_dig(b[i]))
        break;
      if (ndig < 19) {
        m = m * 10 + (unsigned long long)(b[i] - '0');
        ndig++;
      } else {
        e10++;
        sticky |= (b[i] != '0');
      }
    }
    if (i < n && b[i] == '.') {
      i++;
      for (; i < n; i++) {
        if (!is_dig(b[i]))
          break;
        if (ndig < 19) {
          m = m * 10 + (unsigned long long)(b[i] - '0');
          ndig++;
        }
        e10--;
        sticky |= (b[i] != '0');
      }
    }
    if (i < n && (b[i] == 'e' || b[i] == 'E')) {
      size_t j = i + 1;
      int esign = 0, any = 0;
      long ev = 0;
      if (j < n && (b[j] == '+' || b[j] == '-')) {
        esign = (b[j] == '-');
        j++;
      }
      while (j < n && is_dig(b[j])) {
        ev = ev * 10 + (b[j] - '0');
        j++;
        any = 1;
      }
      if (any) {
        e10 += esign ? -ev : ev;
        i = j;
      }
    }
    if (ndig == 0)
      return 0;
    if (sticky)
      m |= 1;
    *outp = scale_dec(m, e10);
  }
  if (ishex) {
    if (sticky)
      m |= 1;
    *outp = scale_bin(m, e2);
  }
  *usedp = i;
  return 1;
}

/* ------------------------------------------------------------------ */
/* float collector + inf/nan                                            */
/* ------------------------------------------------------------------ */

/* Collect up to width characters that could still belong to a floating
 * literal (the caller already consumed the sign). */
static void collect_float(scanner *s, size_t width, char *buf, size_t bufsz,
                          size_t *pn) {
  size_t n = 0;
  int hex = 0, seen_dot = 0, seen_exp = 0;
  for (;;) {
    int c;
    if (n >= width || n + 1 >= bufsz)
      break;
    c = sc_get(s);
    if (c < 0)
      break;
    if ((c >= '0' && c <= '9') ||
        (hex && !seen_exp &&
         ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))) {
      /* digit or hex mantissa digit */
    } else if (c == '.' && !seen_dot && !seen_exp) {
      seen_dot = 1;
    } else if ((c == 'e' || c == 'E') && !hex && !seen_exp && n > 0) {
      seen_exp = 1;
    } else if ((c == 'p' || c == 'P') && hex && !seen_exp && n > 0) {
      seen_exp = 1;
    } else if ((c == 'x' || c == 'X') && n == 1 && buf[0] == '0') {
      hex = 1; /* hex literal prefix */
    } else if ((c == '+' || c == '-') && seen_exp && n > 0 &&
               (buf[n - 1] == 'e' || buf[n - 1] == 'E' ||
                buf[n - 1] == 'p' || buf[n - 1] == 'P')) {
      /* exponent sign */
    } else {
      sc_push(s, c);
      break;
    }
    buf[n] = (char)c;
    n++;
  }
  *pn = n;
}

/* Parse a floating field. Returns 1 (ok), 0 (matching failure) or -1
 * (input failure: EOF where input was required). */
static int match_inf_nan(scanner *s, int first, double *out);

static int scan_float(scanner *s, size_t width, double *outp) {
  int c, neg = 0, i;
  size_t used = 0, lim, n = 0, consumed = 0;
  double v;
  char buf[64];

  /* skip leading white space (not counted against the field width) */
  do
    c = sc_get(s);
  while (c != -1 && is_ws(c));
  if (c == -1)
    return -1;
  if (c == '+' || c == '-') {
    if (width && width <= 1) {
      sc_push(s, c);
      return 0;
    }
    neg = (c == '-');
    used = 1;
    c = sc_get(s);
    if (c == -1) {
      sc_push(s, neg ? '-' : '+');
      return 0;
    }
  }
  if (c == 'i' || c == 'I' || c == 'n' || c == 'N') {
    if (match_inf_nan(s, c, &v)) {
      *outp = neg ? -v : v;
      return 1;
    }
    if (used)
      sc_push(s, neg ? '-' : '+');
    return 0;
  }
  if (!(c >= '0' && c <= '9') && c != '.') {
    sc_push(s, c);
    if (used)
      sc_push(s, neg ? '-' : '+');
    return 0;
  }
  sc_push(s, c);
  lim = width ? (width > used ? width - used : 0) : SIZE_MAX;
  collect_float(s, lim, buf, sizeof buf, &n);
  if (!parse_float_buf(buf, n, &consumed, &v)) {
    for (i = (int)n - 1; i >= 0; i--)
      sc_push(s, (unsigned char)buf[i]);
    sc_push(s, neg ? '-' : '+');
    return 0;
  }
  *outp = neg ? -v : v;
  return 1;
}

/* Match "inf"/"infinity"/"nan" case-insensitively; the first character has
 * already been consumed. Returns 1 and sets *out, or 0 (input restored). */
static int match_inf_nan(scanner *s, int first, double *out) {
  int got[8];
  int n = 1, c, i;
  got[0] = first;
  if (lc(first) == 'i') {
    static const char inf_s[] = "nfinity";
    for (i = 0; i < 7; i++) {
      c = sc_get(s);
      if (c < 0)
        break;
      if (c != inf_s[i] && lc(c) != inf_s[i]) {
        sc_push(s, c);
        break;
      }
      got[n++] = c;
    }
    if (n >= 3) { /* "inf" matched */
      if (n < 8)
        for (i = n - 1; i >= 3; i--)
          sc_push(s, got[i]);
      *out = __builtin_huge_val();
      return 1;
    }
  } else {
    for (i = 0; i < 2; i++) {
      int c2 = sc_get(s);
      if (c2 < 0)
        break;
      if (c2 != "an"[i] && lc(c2) != "an"[i]) {
        sc_push(s, c2);
        break;
      }
      got[n++] = c2;
    }
    if (n >= 3) {
      int c3 = sc_get(s);
      if (c3 == '(') {
        int seq[24], m = 0, closed = 0;
        for (;;) {
          c3 = sc_get(s);
          if (c3 < 0)
            break;
          if (c3 == ')') {
            closed = 1;
            break;
          }
          if (m >= 24 || !(((c3 >= 48 && c3 <= 57) || (c3 >= 65 && c3 <= 90) || (c3 >= 97 && c3 <= 122)) || c3 == '_')) {
            sc_push(s, c3);
            break;
          }
          seq[m++] = c3;
        }
        if (!closed) {
          while (m > 0)
            sc_push(s, seq[--m]);
          sc_push(s, '(');
        }
      }
      *out = __builtin_nan("");
      return 1;
    }
  }
  /* no match: push everything back */
  for (i = n - 1; i >= 0; i--)
    sc_push(s, got[i]);
  return 0;
}

/* ------------------------------------------------------------------ */
/* wide-character helpers (UTF-8 input, UTF-32 wchar_t, locale "C")     */
/* ------------------------------------------------------------------ */

/* Decode one UTF-8 sequence. Returns 1 with *lenp/*cpp set, 0 when more
 * bytes are needed, -1 on an invalid sequence. */
static int utf8_decode(const unsigned char *b, int n, int *lenp, unsigned *cpp) {
  unsigned c0 = b[0];
  int need, i;
  if (c0 < 0x80u) {
    *lenp = 1;
    *cpp = c0;
    return 1;
  }
  if ((c0 & 0xE0u) == 0xC0u) {
    need = 1;
    *cpp = c0 & 0x1Fu;
  } else if ((c0 & 0xE0u) == 0xE0u) {
    need = 2;
    *cpp = c0 & 0x0Fu;
  } else if ((c0 & 0xF0u) == 0xF0u) {
    need = 3;
    *cpp = c0 & 0x07u;
  } else {
    return -1;
  }
  if (n < need + 1)
    return 0;
  for (i = 1; i <= need; i++) {
    if ((b[i] & 0xC0u) != 0x80u)
      return -1;
    *cpp = (*cpp << 6) | (b[i] & 0x3Fu);
  }
  return 1;
}

/* Read one wide character. Returns the number of bytes consumed (0 on EOF);
 * the bytes are copied to bytes[] (at least 4) for pushback. */
static int get_wide(scanner *s, wchar_t *out, unsigned char *bytes) {
  int n = 0, c, k, len;
  unsigned cp = 0;
  for (;;) {
    c = sc_get(s);
    if (c == -1)
      return 0;
    bytes[n++] = (unsigned char)c;
    k = utf8_decode(bytes, n, &len, &cp);
    if (k != 0) {
      if (k < 0) {
        *out = (wchar_t)bytes[0];
        return n;
      }
      *out = (wchar_t)cp;
      return n;
    }
    if (n == 4) {
      *out = (wchar_t)bytes[0];
      return n;
    }
  }
}

static int wide_is_sep(wchar_t wc) {
  return wc == ' ' || (wc >= '\t' && wc <= '\r');
}

/* Wide %ls / %l[ : read wide characters until a separator (set == NULL) or
 * a character outside (inside, for neg_set) the set. Returns 1 (ok),
 * 0 (no match) or -1 (EOF where input was required). */
/* maxel: maximum number of wide elements the receiving object can hold
 * (excluding the trailing null); SIZE_MAX when unlimited (non-strict mode).
 * Returns -2 when the field did not fit into maxel elements (Annex K
 * matching failure). */
static int scan_wstr(scanner *s, size_t width, const unsigned char *set,
                     int neg_set, wchar_t *dst, size_t maxel) {
  wchar_t tmp[512];
  size_t cap = width ? width : 511;
  size_t w = 0;
  int started = 0, eof = 0, capped = 0;

  if (maxel < cap)
    cap = maxel;

  (void)dst;
  for (;;) {
    wchar_t wc;
    unsigned char bytes[4];
    int n, i;
    n = get_wide(s, &wc, bytes);
    if (n == 0) {
      eof = 1;
      break;
    }
    if (set == (const unsigned char *)0) {
      /* %ls: leading separators are skipped, later ones terminate */
      if (wide_is_sep(wc)) {
        if (!started)
          continue;
        for (i = n - 1; i >= 0; i--)
          sc_push(s, bytes[i]);
        break;
      }
    } else {
      int in = (wc < 256) && ((set[wc >> 3] >> (wc & 7)) & 1);
      if (neg_set ? in : !in) {
        for (i = n - 1; i >= 0; i--)
          sc_push(s, bytes[i]);
        break;
      }
    }
    if (w < cap)
      tmp[w] = wc;
    w++;
    started = 1;
    if (w >= cap) {
      capped = 1;
      break;
    }
  }
  if (!started)
    return eof ? -1 : 0;
  /* Annex K matching failure: the receiving object was too small for the
   * field (including the trailing null); the first element of the
   * receiving object is set to L'\0' (K.3.5.3.2 ¶5). */
  if (capped && maxel != SIZE_MAX && (width == 0 || width >= maxel)) {
    if (dst)
      dst[0] = 0;
    return -2;
  }
  tmp[w < 511 ? w : 511] = 0;
  if (dst) {
    size_t i, m = w < 511 ? w : 511;
    for (i = 0; i < m; i++)
      dst[i] = tmp[i];
    dst[m] = 0;
  }
  return 1;
}

/* Wide %lc: read exactly width (default 1) wide characters.  maxel is the
 * receiving-object size in elements (Annex K); returns -2 when width
 * exceeds it (matching failure). */
static int scan_wchars(scanner *s, size_t width, wchar_t *dst, size_t maxel) {
  size_t lim = width ? width : 1, w = 0;
  if (lim > maxel) {
    /* receiving object too small: matching failure; the first element of
     * the receiving object is set to L'\0' (K.3.5.3.2 ¶5) */
    if (dst)
      dst[0] = 0;
    return -2;
  }
  while (w < lim) {
    wchar_t wc;
    unsigned char bytes[4];
    if (get_wide(s, &wc, bytes) == 0)
      break;
    if (dst)
      dst[w] = wc;
    w++;
  }
  return w > 0;
}

/* ------------------------------------------------------------------ */
/* input sources                                                        */
/* ------------------------------------------------------------------ */

typedef struct {
  const char *p;
} strsrc;

static int str_get(void *ctx) {
  strsrc *s = ctx;
  if ((unsigned char)*s->p == 0)
    return -1;
  return (unsigned char)*s->p++;
}

static void str_unget(int c, void *ctx) {
  strsrc *s = ctx;
  if (c >= 0)
    s->p--;
}

static int file_get(void *ctx) {
  return __c23_fgetc((FILE *)ctx);
}

static void file_unget(int c, void *ctx) {
  if (c >= 0)
    __c23_fungetc(c, (FILE *)ctx);
}

/* ------------------------------------------------------------------ */
/* the scanning core                                                    */
/* ------------------------------------------------------------------ */

/* length-modifier codes */
#define LM_NONE 0
#define LM_HH 1
#define LM_H 2
#define LM_L 3
#define LM_LL 4
#define LM_J 5
#define LM_Z 6
#define LM_T 7
#define LM_BIGL 8

static void store_ull(void *p, int lm, unsigned long long v) {
  switch (lm) {
  case LM_HH:
    *(unsigned char *)p = (unsigned char)v;
    break;
  case LM_H:
    *(unsigned short *)p = (unsigned short)v;
    break;
  case LM_Z:
    *(size_t *)p = (size_t)v;
    break;
  case LM_L:
    *(unsigned long *)p = (unsigned long)v;
    break;
  case LM_NONE:
    *(unsigned int *)p = (unsigned int)v;
    break;
  default: /* LM_LL, LM_J */
    *(unsigned long long *)p = v;
    break;
  }
}

static void store_ll(void *p, int lm, long long v) {
  switch (lm) {
  case LM_HH:
    *(signed char *)p = (signed char)v;
    break;
  case LM_H:
    *(short *)p = (short)v;
    break;
  case LM_L:
    *(long *)p = (long)v;
    break;
  case LM_T:
    *(ptrdiff_t *)p = (ptrdiff_t)v;
    break;
  case LM_NONE:
    *(int *)p = (int)v;
    break;
  default: /* LM_LL, LM_J */
    *(long long *)p = (long long)v;
    break;
  }
}

/* Report an Annex K runtime-constraint violation and stop all further
 * input (K.3.5.3.2 ¶3).  The handler is called exactly once. */
static int strict_violation(const char *what) {
  __c23_constraint_violation(what, NULL, EINVAL);
  return -1; /* EOF */
}

/* Store a converted float value into the receiving object.  Kept as a
 * separate function: c23cc miscompiles the double->long double conversion
 * when it is emitted after a conditional branch inside the scanning loop. */
static void c23_store_float(void *p, int lm, double v) {
  if (lm == LM_BIGL)
    *(long double *)p = (long double)v;
  else if (lm == LM_L)
    *(double *)p = v;
  else
    *(float *)p = (float)v;
}

static int vscan_impl(int (*get)(void *ctx), void (*unget)(int c, void *ctx),
                      void *ctx, const char *fmt, va_list ap, int strict) {
  scanner s;
  const char *f = fmt;
  int assigned = 0;

  s.get = get;
  s.unget = unget;
  s.ctx = ctx;
  s.nback = 0;
  s.nread = 0;
  s.strict = strict;

  while (*f) {
    if (is_ws((unsigned char)*f)) {
      /* whitespace directive: matches any amount of input whitespace */
      int c;
      for (;;) {
        c = sc_get(&s);
        if (c == -1 || !is_ws(c))
          break;
      }
      if (c != -1)
        sc_push(&s, c);
      while (is_ws((unsigned char)*f))
        f++;
      continue;
    }
    if (*f != '%') {
      /* ordinary character: must match exactly */
      int c = sc_get(&s);
      if (c == -1) {
        assigned = -1; /* input failure */
        break;
      }
      if (c != (unsigned char)*f) {
        sc_push(&s, c);
        break; /* matching failure */
      }
      f++;
      continue;
    }
    f++;
    if (*f == '%') {
      /* %% : literal percent sign */
      int c = sc_get(&s);
      if (c == -1) {
        assigned = -1;
        break;
      }
      if (c != '%') {
        sc_push(&s, c);
        break;
      }
      f++;
      continue;
    }
    {
      int suppress = 0, lm = LM_NONE, conv, r = 0;
      size_t width = 0;
      if (*f == '*') {
        suppress = 1;
        f++;
      }
      while (is_dig((unsigned char)*f)) {
        width = width * 10u + (size_t)(*f - '0');
        f++;
      }
      if (f[0] == 'h' && f[1] == 'h') {
        lm = LM_HH;
        f += 2;
      } else if (f[0] == 'l' && f[1] == 'l') {
        lm = LM_LL;
        f += 2;
      } else if (*f == 'h') {
        lm = LM_H;
        f++;
      } else if (*f == 'l') {
        lm = LM_L;
        f++;
      } else if (*f == 'j') {
        lm = LM_J;
        f++;
      } else if (*f == 'z') {
        lm = LM_Z;
        f++;
      } else if (*f == 't') {
        lm = LM_T;
        f++;
      } else if (*f == 'L') {
        lm = LM_BIGL;
        f++;
      }
      conv = *f;
      if (conv == '\0')
        break;
      f++;
      switch (conv) {
      case 'd':
      case 'i': {
        unsigned long long v;
        int neg;
        r = conv_int(&s, width, conv == 'd' ? 10 : 0, &neg, &v);
        if (r == 1 && !suppress) {
          void *p = va_arg(ap, void *);
          if (s.strict && !p)
            return strict_violation("scanf_s: null pointer for %d/%i");
          store_ll(p, lm, (long long)(neg ? 0ULL - v : v));
        }
        break;
      }
      case 'u':
      case 'o':
      case 'x':
      case 'X':
      case 'b':
      case 'B': {
        unsigned long long v;
        int neg;
        int base = conv == 'u' ? 10 : conv == 'o' ? 8
                   : (conv == 'b' || conv == 'B') ? 2 : 16;
        r = conv_int(&s, width, base, &neg, &v);
        if (r == 1 && !suppress) {
          void *p = va_arg(ap, void *);
          if (s.strict && !p)
            return strict_violation("scanf_s: null pointer for %u/%o/%x/%b");
          store_ull(p, lm, neg ? 0ULL - v : v);
        }
        break;
      }
      case 'a':
      case 'A':
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G': {
        double v;
        r = scan_float(&s, width, &v);
        if (r == 1 && !suppress) {
          void *p = va_arg(ap, void *);
          if (s.strict && !p)
            return strict_violation("scanf_s: null pointer for %a/%e/%f/%g");
          c23_store_float(p, lm, v);
        }
        break;
      }
      case 'n':
        if (!suppress) {
          void *p = va_arg(ap, void *);
          if (s.strict && !p)
            return strict_violation("scanf_s: null pointer for %n");
          store_ll(p, lm, (long long)s.nread);
        }
        break;
      case 's':
      case 'c':
      case '[': {
        unsigned char set[32];
        int neg_set = 0;
        if (conv == '[') {
          int j;
          int tmp[256];
          int tn = 0, lo, hi;
          for (j = 0; j < 32; j++)
            set[j] = 0;
          if (*f == '^') {
            neg_set = 1;
            f++;
          }
          if (*f == ']') {
            set[']' >> 3] |= (unsigned char)(1u << (']' & 7));
            f++;
          }
          while (*f && *f != ']')
            tmp[tn++] = (unsigned char)*f++;
          if (*f == ']')
            f++;
          for (j = 0; j < tn;) {
            if (j + 2 < tn && tmp[j + 1] == '-') {
              lo = tmp[j];
              hi = tmp[j + 2];
              if (lo <= hi) {
                for (; lo <= hi; lo++)
                  set[lo >> 3] |= (unsigned char)(1u << (lo & 7));
                j += 3;
                continue;
              }
            }
            set[tmp[j] >> 3] |= (unsigned char)(1u << (tmp[j] & 7));
            j++;
          }
        }
        {
          /* Annex K: the c, s and [ conversions take a pair of arguments
           * (pointer, rsize_t size) unless assignment-suppressed (K.3.5.3.2
           * ¶4).  The size must be in [1, RSIZE_MAX]. */
          void *dstp = NULL;
          rsize_t sz = 0;
          if (s.strict && !suppress) {
            dstp = va_arg(ap, void *);
            if (!dstp)
              return strict_violation(
                  "scanf_s: null pointer for %c/%s/%[");
            sz = va_arg(ap, rsize_t);
            if (sz == 0 || sz > RSIZE_MAX)
              return strict_violation(
                  "scanf_s: size argument out of range for %c/%s/%[");
          }
          if (conv == 's') {
            if (lm == LM_L) {
              wchar_t *dst = suppress ? 0
                             : s.strict ? (wchar_t *)dstp
                                        : va_arg(ap, wchar_t *);
              r = scan_wstr(&s, width, 0, 0, dst, s.strict ? (size_t)sz : SIZE_MAX);
              if (r == -2)
                r = 0; /* receiving object too small: matching failure */
            } else {
              char *dst = suppress ? 0
                          : s.strict ? (char *)dstp
                                     : va_arg(ap, char *);
              int c2;
              size_t w = 0, lim2 = width ? width : SIZE_MAX;
              if (s.strict && sz - 1 < lim2)
                lim2 = sz - 1; /* leave room for the trailing null */
              for (;;) {
                c2 = sc_get(&s);
                if (c2 == -1)
                  break;
                if (!is_ws(c2))
                  break;
              }
              if (c2 == -1) {
                r = -1;
                break;
              }
              while (w < lim2 && c2 != -1 && !is_ws(c2)) {
                if (dst)
                  dst[w] = (char)c2;
                w++;
                c2 = sc_get(&s);
              }
              if (c2 != -1)
                sc_push(&s, c2);
              if (s.strict && w == lim2 && (width == 0 || width > sz - 1) &&
                  c2 != -1 && !is_ws(c2)) {
                /* the field does not fit into the receiving object
                 * (including the trailing null): matching failure;
                 * the first element of the receiving object is set to
                 * '\0' (K.3.5.3.2 ¶5, Example 2) */
                if (dst)
                  dst[0] = 0;
                r = 0;
                break;
              }
              if (dst)
                dst[w] = 0;
              r = w > 0 ? 1 : 0;
            }
          } else if (conv == 'c') {
            if (lm == LM_L) {
              wchar_t *dst = suppress ? 0
                             : s.strict ? (wchar_t *)dstp
                                        : va_arg(ap, wchar_t *);
              r = scan_wchars(&s, width, dst, s.strict ? (size_t)sz : SIZE_MAX);
              if (r == -2)
                r = 0; /* width exceeds the receiving object */
              else
                r = r ? 1 : -1;
            } else {
              size_t lim2 = width ? width : 1, w = 0;
              char *dst = suppress ? 0
                          : s.strict ? (char *)dstp
                                     : va_arg(ap, char *);
              if (s.strict && lim2 > sz) {
                /* receiving object too small: matching failure; the first
                 * element of the receiving object is set to '\0'
                 * (K.3.5.3.2 ¶5) */
                if (dst)
                  dst[0] = 0;
                r = 0;
              } else {
              while (w < lim2) {
                int c2 = sc_get(&s);
                if (c2 == -1)
                  break;
                if (dst)
                  dst[w] = (char)c2;
                w++;
              }
              r = w > 0 ? 1 : -1;
              }
            }
          } else { /* '[' */
            if (lm == LM_L) {
              wchar_t *dst = suppress ? 0
                             : s.strict ? (wchar_t *)dstp
                                        : va_arg(ap, wchar_t *);
              r = scan_wstr(&s, width, set, neg_set, dst,
                            s.strict ? (size_t)sz : SIZE_MAX);
              if (r == -2)
                r = 0; /* receiving object too small: matching failure */
            } else {
              char *dst = suppress ? 0
                          : s.strict ? (char *)dstp
                                     : va_arg(ap, char *);
              size_t w = 0, lim2 = width ? width : SIZE_MAX;
              if (s.strict && sz - 1 < lim2)
                lim2 = sz - 1; /* leave room for the trailing null */
              int c2, hit_eof = 0;
              for (;;) {
                c2 = sc_get(&s);
                if (c2 == -1) {
                  hit_eof = 1;
                  break;
                }
                {
                  int in = (set[c2 >> 3] >> (c2 & 7)) & 1;
                  if (neg_set ? in : !in) {
                    sc_push(&s, c2);
                    break;
                  }
                }
                if (dst)
                  dst[w] = (char)c2;
                w++;
                if (w >= lim2)
                  break;
              }
              if (w == 0)
                r = hit_eof ? -1 : 0;
              else if (s.strict && w >= lim2 &&
                       (width == 0 || width > sz - 1)) {
                /* the buffer filled up: peek to see whether the field
                 * continues (K.3.5.3.2 ¶5 matching failure) */
                int c3 = sc_get(&s);
                int in3 = c3 != -1 && ((set[c3 >> 3] >> (c3 & 7)) & 1);
                if (c3 != -1)
                  sc_push(&s, c3);
                if (neg_set ? !in3 : in3) {
                  /* the field does not fit into the receiving object
                   * (including the trailing null): matching failure;
                   * the first element of the receiving object is set to
                   * '\0' (K.3.5.3.2 ¶5) */
                  if (dst)
                    dst[0] = 0;
                  r = 0; /* matching failure */
                } else {
                  if (dst)
                    dst[w] = 0;
                  r = 1;
                }
              } else {
                if (dst)
                  dst[w] = 0;
                r = 1;
              }
            }
          }
        }
        break;
      }
      case 'p': {
        /* pointer: "(nil)" or a hex value (as written by %p) */
        unsigned long long v;
        int neg, c2 = sc_get(&s);
        if (c2 == -1) {
          r = -1;
          break;
        }
        if (c2 == '(') {
          static const char nil_s[] = "(nil)";
          char b[5];
          int i, ok = 1;
          for (i = 1; i < 5; i++) {
            int c3 = sc_get(&s);
            if (c3 == -1) {
              ok = 0;
              break;
            }
            b[i] = (char)c3;
            if (c3 != nil_s[i]) {
              while (i >= 1)
                sc_push(&s, b[i--]);
              sc_push(&s, '(');
              ok = 0;
              break;
            }
          }
          if (ok) {
            if (!suppress) {
              void *p = va_arg(ap, void *);
              if (s.strict && !p)
                return strict_violation("scanf_s: null pointer for %p");
              *(void **)p = (void *)0;
            }
            r = 1;
          } else
            r = 0;
        } else {
          sc_push(&s, c2);
          r = conv_int(&s, width, 16, &neg, &v);
          if (r == 1 && !suppress) {
            void *p = va_arg(ap, void *);
            if (s.strict && !p)
              return strict_violation("scanf_s: null pointer for %p");
            *(void **)p = (void *)(size_t)(neg ? 0ULL - v : v);
          }
        }
        break;
      }
      default:
        goto done;
      }
      if (r < 0) {
        if (assigned == 0)
          assigned = -1; /* input failure */
        break;
      }
      if (r == 0)
        break; /* matching failure */
      if (!suppress)
        assigned++;
    }
  }
done:
  sc_flush(&s);
  return assigned;
}

/* Annex K entry points: __c23_vscan keeps the historical (non-strict)
 * behavior of the scanf family; __c23_vscan_s runs the same core in strict
 * mode (K.3.5.3.2): null receiving pointers are runtime-constraint
 * violations and the c/s/[ conversions consume an rsize_t size argument. */
int __c23_vscan(int (*get)(void *ctx), void (*unget)(int c, void *ctx),
                void *ctx, const char *fmt, va_list ap) {
  return vscan_impl(get, unget, ctx, fmt, ap, 0);
}

int __c23_vscan_s(int (*get)(void *ctx), void (*unget)(int c, void *ctx),
                  void *ctx, const char *fmt, va_list ap) {
  return vscan_impl(get, unget, ctx, fmt, ap, 1);
}

int vsscanf(const char *restrict s, const char *restrict fmt, va_list ap) {
  strsrc src;
  src.p = s;
  return __c23_vscan(str_get, str_unget, &src, fmt, ap);
}

int sscanf(const char *restrict s, const char *restrict fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsscanf(s, fmt, ap);
  va_end(ap);
  return r;
}

int vfscanf(FILE *restrict f, const char *restrict fmt, va_list ap) {
  return __c23_vscan(file_get, file_unget, f, fmt, ap);
}

int vscanf(const char *restrict fmt, va_list ap) {
  return vfscanf(stdin, fmt, ap);
}

int fscanf(FILE *restrict f, const char *restrict fmt, ...) {
  int r;
  va_list ap;
  va_start(ap, fmt);
  r = vfscanf(f, fmt, ap);
  va_end(ap);
  return r;
}

int scanf(const char *restrict fmt, ...) {
  int r;
  va_list ap;
  va_start(ap, fmt);
  r = vfscanf(stdin, fmt, ap);
  va_end(ap);
  return r;
}

/* The wide-string variants (swscanf / vswscanf / fwscanf / wscanf ...) live
 * in wchar/wscanf.c, which translates the wide format through wfmt.h; they
 * were also defined here, which made any program using both swscanf and the
 * other wide scan functions fail to link with a duplicate symbol. */
