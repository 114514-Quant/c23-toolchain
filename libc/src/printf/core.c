/* printf family — formatting core (__c23_vformat).
 *
 * Implements the C23 formatted-output conversions shared by every printf
 * variant (fprintf/printf/sprintf/snprintf and the v* forms live in
 * stream.c and buf.c). The floating-point conversions are exact: the binary
 * value is decomposed into mantissa * 2^exp and expanded into its full
 * decimal digit string with arbitrary-precision arithmetic, then rounded
 * half-to-even at the requested digit, which matches glibc for every input
 * (including subnormals, 1e300 and long double). %a/%A print the exact hex
 * representation (glibc style: 0x1.xxx for double, 0xH.hhh carrying the x87
 * mantissa for long double). %b/%B and the C23 wN/wfN length modifiers are
 * supported.
 *
 * Only the "C" locale exists (docs/DESIGN.md §2); %s/%c are bytes, %ls/%lc
 * convert UTF-32 to UTF-8.
 */
#include <stdint.h>
#include <wchar.h>
#include "../internal/annexk.h" /* __c23_constraint_violation (Annex K strict mode) */
#include "../internal/stdio_impl.h"
#include "../dfp/stdio/dfp_stdio.h" /* decimal H/D/DD conversions */

/* ------------------------------------------------------------------ */
/* small helpers (no <string.h>: the string module may not be linked)  */

static int c_strlen(const char *s) {
  int n = 0;
  while (s[n])
    n++;
  return n;
}

static void dfp_cpy(void *d, const void *s, int n) {
  char *a = (char *)d;
  const char *b = (const char *)s;
  while (n--)
    *a++ = *b++;
}

/* ------------------------------------------------------------------ */
/* arbitrary-precision unsigned integers (base 2^32, little-endian)   */

#define BN_LIMBS 1400 /* covers 5^16445 * 2^64 (long double subnormal) */

typedef struct {
  unsigned int l[BN_LIMBS];
  int n;
} bn;

static void bn_set_u64(bn *x, unsigned long long v) {
  x->l[0] = (unsigned int)v;
  x->l[1] = (unsigned int)(v >> 32);
  x->n = x->l[1] ? 2 : 1;
}

/* x *= m (m < 2^31) */
static void bn_mul_u32(bn *x, unsigned int m) {
  unsigned long long c = 0;
  int i;
  for (i = 0; i < x->n; i++) {
    unsigned long long t = (unsigned long long)x->l[i] * m + c;
    x->l[i] = (unsigned int)t;
    c = t >> 32;
  }
  while (c && x->n < BN_LIMBS) {
    x->l[x->n++] = (unsigned int)c;
    c >>= 32;
  }
}

/* x <<= bits */
static void bn_shl(bn *x, int bits) {
  int lb = bits >> 5, rb = bits & 31, i;
  if (bits == 0)
    return;
  for (i = x->n - 1; i >= 0; i--)
    x->l[i + lb] = x->l[i];
  for (i = 0; i < lb; i++)
    x->l[i] = 0;
  x->n += lb;
  if (rb) {
    unsigned int carry = 0;
    for (i = 0; i < x->n; i++) {
      unsigned int nc = x->l[i] >> (32 - rb);
      x->l[i] = (x->l[i] << rb) | carry;
      carry = nc;
    }
    if (carry && x->n < BN_LIMBS)
      x->l[x->n++] = carry;
  }
  while (x->n > 1 && x->l[x->n - 1] == 0)
    x->n--;
}

/* x /= d (d < 2^31), returns remainder */
static unsigned int bn_div_u32(bn *x, unsigned int d) {
  unsigned long long rem = 0;
  int i;
  for (i = x->n - 1; i >= 0; i--) {
    unsigned long long cur = (rem << 32) | x->l[i];
    x->l[i] = (unsigned int)(cur / d);
    rem = cur % d;
  }
  while (x->n > 1 && x->l[x->n - 1] == 0)
    x->n--;
  return (unsigned int)rem;
}

/* decimal digits of x (destroyed) into buf, most significant first;
 * returns the digit count */
static int bn_to_dec(bn *x, char *buf) {
  int len = 0, i, j;
  if (x->n == 1 && x->l[0] == 0) {
    buf[0] = '0';
    return 1;
  }
  while (!(x->n == 1 && x->l[0] == 0)) {
    unsigned int r = bn_div_u32(x, 1000000000u);
    int last = (x->n == 1 && x->l[0] == 0);
    if (last) {
      while (r) {
        buf[len++] = (char)('0' + r % 10);
        r /= 10;
      }
    } else {
      for (i = 0; i < 9; i++) {
        buf[len++] = (char)('0' + r % 10);
        r /= 10;
      }
    }
  }
  for (i = 0, j = len - 1; i < j; i++, j--) {
    char t = buf[i];
    buf[i] = buf[j];
    buf[j] = t;
  }
  return len;
}

/* ------------------------------------------------------------------ */
/* exact decimal expansion of m * 2^e (m > 0)                          */

#define MAX_INT_DIGITS 5000   /* long double max ~1.19e4932 */
#define MAX_FRAC_DIGITS 16500 /* long double subnormal: 2^-16445 */
#define MAX_PREC 16000        /* clamp for absurd precisions */

typedef struct {
  /* digits live at d[st .. st+nint+nfrac); st is 1 normally and becomes 0
   * when a rounding carry prepends a digit. One spare slot at the front. */
  char d[1 + MAX_INT_DIGITS + MAX_FRAC_DIGITS];
  int st;
  int nint;  /* integer digits (>= 1) */
  int nfrac; /* exact fraction digits (0 = the value is an integer) */
} exact;

/* value = m * 2^e, m > 0 */
static void exact_init(exact *x, unsigned long long m, int e) {
  bn b;
  int i;
  x->st = 1;
  if (e >= 0) {
    bn_set_u64(&b, m);
    if (e > 0)
      bn_shl(&b, e);
    x->nint = bn_to_dec(&b, x->d + 1);
    x->nfrac = 0;
  } else {
    int s = -e, t, L;
    /* decimal digits of m * 5^s: at most s + 20 (5^s < 10^s, m < 2^64),
     * and s reaches 16445 for a subnormal long double */
    char tmp[MAX_FRAC_DIGITS + 32];
    bn_set_u64(&b, m);
    for (t = s; t >= 13; t -= 13)
      bn_mul_u32(&b, 1220703125u); /* 5^13 */
    for (; t > 0; t--)
      bn_mul_u32(&b, 5u);
    /* value = b / 10^s */
    L = bn_to_dec(&b, tmp);
    if (L > s) {
      x->nint = L - s;
      for (i = 0; i < x->nint; i++)
        x->d[1 + i] = tmp[i];
      for (i = 0; i < s; i++)
        x->d[1 + x->nint + i] = tmp[x->nint + i];
      x->nfrac = s;
    } else {
      x->d[1] = '0';
      for (i = 0; i < s; i++)
        x->d[2 + i] = (i < s - L) ? '0' : tmp[i - (s - L)];
      x->nint = 1;
      x->nfrac = s;
    }
  }
}

/* Round the digit string keeping the first k digits (positions relative to
 * the start of the integer part), half-to-even. May prepend a digit
 * (st becomes 0, nint grows). */
static void exact_round_at(exact *x, int k) {
  int total = x->nint + x->nfrac, up = 0, i, j;
  if (k >= total)
    return;
  if (x->d[x->st + k] > '5') {
    up = 1;
  } else if (x->d[x->st + k] == '5') {
    int any = 0;
    for (j = x->st + k + 1; j < x->st + total; j++)
      if (x->d[j] != '0') {
        any = 1;
        break;
      }
    if (any) {
      up = 1;
    } else {
      char last = (k > 0) ? x->d[x->st + k - 1] : '0';
      up = (last - '0') & 1;
    }
  }
  if (!up)
    return;
  for (i = x->st + k - 1; i >= x->st; i--) {
    if (x->d[i] == '9') {
      x->d[i] = '0';
    } else {
      x->d[i]++;
      return;
    }
  }
  /* carry out of the front: prepend a '1' in the spare slot */
  x->st = 0;
  x->d[0] = '1';
  x->nint++;
}

/* Extract N significant digits (rounded half-to-even) into buf.
 * Writes N digits, or N+1 ("1" followed by N zeros) when rounding carried
 * into a new leading digit; *e10 receives the decimal exponent of the first
 * digit (already adjusted in the carry case). Value must be nonzero. */
static void exact_sig(const exact *x, int N, char *buf, int *e10) {
  int total = x->nint + x->nfrac, i = x->st, j, X;
  while (i < x->st + total && x->d[i] == '0')
    i++;
  X = x->nint - 1 - (i - x->st);
  for (j = 0; j < N; j++)
    buf[j] = (i + j < x->st + total) ? x->d[i + j] : '0';
  {
    int up = 0;
    char nx = (i + N < x->st + total) ? x->d[i + N] : '0';
    if (nx > '5') {
      up = 1;
    } else if (nx == '5') {
      int any = 0;
      for (j = i + N + 1; j < x->st + total; j++)
        if (x->d[j] != '0') {
          any = 1;
          break;
        }
      if (any)
        up = 1;
      else
        up = (buf[N - 1] - '0') & 1;
    }
    if (up) {
      for (j = N - 1; j >= 0; j--) {
        if (buf[j] == '9')
          buf[j] = '0';
        else {
          buf[j]++;
          *e10 = X;
          return;
        }
      }
      for (j = N; j > 0; j--)
        buf[j] = buf[j - 1];
      buf[0] = '1';
      *e10 = X + 1;
      return;
    }
  }
  *e10 = X;
}

/* ------------------------------------------------------------------ */
/* output emission                                                    */

typedef struct {
  void (*out)(void *ctx, const char *s, size_t n);
  void *ctx;
  unsigned long long n;
  int strict;   /* Annex K mode: %n and null %s are runtime-constraint violations */
  int violated; /* strict mode: set once a violation has been reported */
} emitter;

static void emit(emitter *e, const char *s, size_t n) {
  if (n == 0)
    return;
  e->out(e->ctx, s, n);
  e->n += n;
}

static void emit_pad(emitter *e, char c, int n) {
  char b[32];
  int i;
  if (n <= 0)
    return;
  for (i = 0; i < 32; i++)
    b[i] = c;
  while (n >= 32) {
    emit(e, b, 32);
    n -= 32;
  }
  if (n > 0)
    emit(e, b, (size_t)n);
}

/* ------------------------------------------------------------------ */
/* length modifiers                                                   */

enum {
  L_INT,
  L_CHAR,   /* hh */
  L_SHORT,  /* h */
  L_LONG,   /* l */
  L_LLONG,  /* ll */
  L_INTMAX, /* j */
  L_SIZE,   /* z */
  L_PTRDIFF,/* t */
  L_LDOUBLE,/* L */
  L_W8,
  L_W16,
  L_W32,
  L_W64,
  L_WF8,
  L_WF16,
  L_WF32,
  L_WF64,
  L_DEC32,  /* H   (C23 _Decimal32) */
  L_DEC64,  /* D   (C23 _Decimal64) */
  L_DEC128  /* DD  (C23 _Decimal128) */
};

static long long read_sint(va_list ap, int len) {
  switch (len) {
  case L_CHAR:
    return (signed char)va_arg(ap, int);
  case L_SHORT:
    return (short)va_arg(ap, int);
  case L_LONG:
    return (long long)va_arg(ap, long);
  case L_LLONG:
    return va_arg(ap, long long);
  case L_INTMAX:
    return (long long)va_arg(ap, intmax_t);
  case L_SIZE:
    return (long long)va_arg(ap, size_t);
  case L_PTRDIFF:
    return (long long)va_arg(ap, ptrdiff_t);
  case L_W8:
    return (int8_t)va_arg(ap, int);
  case L_W16:
    return (int16_t)va_arg(ap, int);
  case L_W32:
    return (int32_t)va_arg(ap, int);
  case L_W64:
    return (int64_t)va_arg(ap, long long);
  case L_WF8:
    return va_arg(ap, int); /* int_fast8_t promotes to int */
  case L_WF16:
    return sizeof(int_fast16_t) == 8 ? (long long)va_arg(ap, long)
                                     : (long long)va_arg(ap, int);
  case L_WF32:
    return sizeof(int_fast32_t) == 8 ? (long long)va_arg(ap, long)
                                     : (long long)va_arg(ap, int);
  case L_WF64:
    return (long long)va_arg(ap, long);
  default:
    return (long long)va_arg(ap, int);
  }
}

static unsigned long long read_uint(va_list ap, int len) {
  switch (len) {
  case L_CHAR:
    return (unsigned char)va_arg(ap, unsigned int);
  case L_SHORT:
    return (unsigned short)va_arg(ap, unsigned int);
  case L_LONG:
    return va_arg(ap, unsigned long);
  case L_LLONG:
    return va_arg(ap, unsigned long long);
  case L_INTMAX:
    return (unsigned long long)va_arg(ap, uintmax_t);
  case L_SIZE:
    return (unsigned long long)va_arg(ap, size_t);
  case L_PTRDIFF:
    return (unsigned long long)va_arg(ap, ptrdiff_t);
  case L_W8:
    return (uint8_t)va_arg(ap, unsigned int);
  case L_W16:
    return (uint16_t)va_arg(ap, unsigned int);
  case L_W32:
    return (uint32_t)va_arg(ap, unsigned int);
  case L_W64:
    return (uint64_t)va_arg(ap, unsigned long long);
  case L_WF8:
    return va_arg(ap, unsigned int); /* uint_fast8_t promotes to unsigned int */
  case L_WF16:
    return sizeof(uint_fast16_t) == 8 ? va_arg(ap, unsigned long)
                                      : va_arg(ap, unsigned int);
  case L_WF32:
    return sizeof(uint_fast32_t) == 8 ? va_arg(ap, unsigned long)
                                      : va_arg(ap, unsigned int);
  case L_WF64:
    return va_arg(ap, unsigned long);
  default:
    return va_arg(ap, unsigned int);
  }
}

/* ------------------------------------------------------------------ */
/* integer digits                                                     */

/* digits of v in `base` (2, 8, 10, 16), lowercase, into buf; returns count */
static int utoa_base(unsigned long long v, int base, char *buf) {
  static const char hex[] = "0123456789abcdef";
  char tmp[70];
  int n = 0, i;
  if (v == 0) {
    buf[0] = '0';
    return 1;
  }
  while (v) {
    tmp[n++] = hex[v % (unsigned)base];
    v /= (unsigned long long)base;
  }
  for (i = 0; i < n; i++)
    buf[i] = tmp[n - 1 - i];
  return n;
}

/* ------------------------------------------------------------------ */
/* floating point decomposition                                        */

typedef struct {
  int neg;
  int kind;             /* 0 finite, 1 inf, 2 nan */
  unsigned long long m; /* full significand as an integer */
  int e;                /* value = m * 2^e (finite, nonzero) */
  int is_ld;            /* long double (x87 80-bit) */
  int exp_field;        /* raw biased exponent field (for %a) */
} fval;

static void fval_load(fval *fv, long double ld, int is_ld) {
  if (is_ld) {
    union {
      long double ld;
      struct {
        unsigned long long m;
        unsigned short se;
      } p;
    } u;
    int E;
    u.ld = ld;
    fv->neg = (u.p.se >> 15) & 1;
    E = u.p.se & 0x7fff;
    fv->is_ld = 1;
    fv->exp_field = E;
    fv->kind = 0;
    if (E == 0x7fff) {
      fv->kind = (u.p.m & 0x7fffffffffffffffULL) ? 2 : 1;
      fv->m = 0;
      fv->e = 0;
    } else if (u.p.m == 0) {
      fv->m = 0; /* zero (incl. -0.0): marked by m == 0 */
      fv->e = 0;
    } else if (E == 0) {
      fv->m = u.p.m;
      fv->e = -16445; /* subnormal */
    } else {
      fv->m = u.p.m;
      fv->e = E - 16446;
    }
  } else {
    union {
      double d;
      unsigned long long u;
    } u;
    int E;
    u.d = (double)ld;
    fv->neg = (int)(u.u >> 63);
    E = (int)((u.u >> 52) & 0x7ff);
    fv->is_ld = 0;
    fv->exp_field = E;
    fv->kind = 0;
    if (E == 0x7ff) {
      fv->kind = (u.u & 0xfffffffffffffULL) ? 2 : 1;
      fv->m = 0;
      fv->e = 0;
    } else if (E == 0) {
      fv->m = u.u & 0xfffffffffffffULL; /* 0 for +-0.0, subnormal otherwise */
      fv->e = -1074;
    } else {
      fv->m = (u.u & 0xfffffffffffffULL) | (1ULL << 52);
      fv->e = E - 1075;
    }
  }
}

/* ------------------------------------------------------------------ */
/* float formatting: %f %e %g (finite values, no sign)                 */

#define FBUF (MAX_INT_DIGITS + MAX_FRAC_DIGITS + 64)

/* append the exponent part "e±XX" (at least two digits; long double
 * exponents reach ±4951, so up to four digits) */
static int put_exp(char *b, int X, int upper) {
  char digs[12];
  int p = 0, n = 0;
  b[p++] = upper ? 'E' : 'e';
  if (X < 0) {
    X = -X;
    b[p++] = '-';
  } else {
    b[p++] = '+';
  }
  do {
    digs[n++] = (char)('0' + X % 10);
    X /= 10;
  } while (X > 0);
  while (n < 2) /* at least two exponent digits */
    digs[n++] = '0';
  while (n > 0)
    b[p++] = digs[--n];
  return p;
}

/* strip trailing zeros of the fraction; drop a bare trailing point */
static int strip_zeros(char *b, int p) {
  int dot = -1, i;
  for (i = 0; i < p; i++)
    if (b[i] == '.')
      dot = i;
  if (dot < 0)
    return p;
  while (p > dot + 1 && b[p - 1] == '0')
    p--;
  if (p == dot + 1)
    p = dot;
  return p;
}

/* conv: 'f', 'e' or 'g'; prec/alt as parsed. Returns body length. */
static int fmt_float_dec(fval *fv, int conv, int prec, int alt, int upper, char *body) {
  exact x;
  int p = 0, i;

  if (fv->m == 0) { /* +-0.0 */
    if (conv == 'f' || conv == 'e') {
      body[p++] = '0';
      if (prec > 0 || alt) {
        body[p++] = '.';
        for (i = 0; i < prec; i++)
          body[p++] = '0';
      }
      if (conv == 'e')
        p += put_exp(body + p, 0, upper);
      return p;
    }
    /* %g of 0: "0", or "0.00000" with # */
    body[p++] = '0';
    if (alt) {
      body[p++] = '.';
      for (i = 0; i < prec - 1; i++)
        body[p++] = '0';
    }
    return p;
  }

  exact_init(&x, fv->m, fv->e);

  if (conv == 'f') {
    int nint;
    exact_round_at(&x, x.nint + prec);
    nint = x.nint;
    for (i = 0; i < nint; i++)
      body[p++] = x.d[x.st + i];
    if (prec > 0 || alt) {
      body[p++] = '.';
      for (i = 0; i < prec; i++)
        body[p++] = (i < x.nfrac) ? x.d[x.st + nint + i] : '0';
    }
    return p;
  }

  if (conv == 'e') {
    char dig[FBUF];
    int nd, X, j;
    nd = prec + 1;
    exact_sig(&x, nd, dig, &X);
    /* nd digits, or nd+1 ("1" + nd zeros) after a carry */
    body[p++] = dig[0];
    if (prec > 0 || alt) {
      body[p++] = '.';
      for (j = 1; j <= prec; j++)
        body[p++] = (j < nd + 1) ? dig[j] : '0';
    }
    p += put_exp(body + p, X, upper);
    return p;
  }

  /* %g: prec significant digits (prec 0 -> 1) */
  {
    char dig[FBUF];
    int nd, X, j, fn;
    if (prec == 0)
      prec = 1;
    nd = prec;
    exact_sig(&x, nd, dig, &X);
    /* digits available: nd, or nd+1 ("1" + nd zeros) after a carry */
    if (X < -4 || X >= prec) {
      /* e style with prec-1 digits after the point */
      body[p++] = dig[0];
      fn = nd - 1; /* fraction digits available (<= prec-1) */
      if (alt)
        fn = prec - 1;
      if (fn > 0 || alt) {
        body[p++] = '.';
        for (j = 1; j <= fn; j++)
          body[p++] = (j < nd + 1) ? dig[j] : '0';
      }
      if (!alt)
        p = strip_zeros(body, p); /* strip mantissa zeros only */
      p += put_exp(body + p, X, upper);
      return p;
    }
    /* f style with prec-1-X digits after the point */
    if (X >= 0) {
      for (j = 0; j <= X; j++)
        body[p++] = (j < nd + 1) ? dig[j] : '0';
      fn = prec - 1 - X;
      if (fn > 0 || alt) {
        body[p++] = '.';
        for (j = 0; j < fn; j++) {
          int idx = X + 1 + j;
          body[p++] = (idx < nd + 1) ? dig[idx] : '0';
        }
      }
    } else {
      body[p++] = '0';
      body[p++] = '.';
      for (j = 0; j < -X - 1; j++)
        body[p++] = '0';
      for (j = 0; j < prec; j++)
        body[p++] = (j < nd + 1) ? dig[j] : '0';
    }
    if (!alt)
      p = strip_zeros(body, p);
    return p;
  }
}

/* ------------------------------------------------------------------ */
/* float formatting: %a (finite values, no sign)                       */

static int fmt_float_hex(fval *fv, int upper, int prec, int alt, char *body) {
  static const char lo[] = "0123456789abcdef";
  static const char up[] = "0123456789ABCDEF";
  const char *hex = upper ? up : lo;
  int nib[24]; /* fraction nibble values */
  int nnib, lead, X, p = 0, i;

  if (fv->m == 0) { /* +-0.0 */
    lead = 0;
    X = 0;
    nnib = 0;
    if (prec > 0) {
      for (i = 0; i < prec && i < 24; i++)
        nib[i] = 0;
      nnib = prec < 24 ? prec : 24;
    }
  } else if (fv->is_ld) {
    unsigned long long m = fv->m;
    int E = fv->exp_field;
    X = (E == 0) ? -16385 : E - 16386;
    lead = (int)((m >> 60) & 0xf);
    for (i = 0; i < 15; i++)
      nib[i] = (int)((m >> ((14 - i) * 4)) & 0xf);
    nnib = 15;
  } else {
    unsigned long long m = fv->m;
    int E = fv->exp_field;
    if (E == 0) {
      X = -1022;
      lead = 0;
      m &= ~(1ULL << 52);
    } else {
      X = E - 1023;
      lead = 1;
      m &= ~(1ULL << 52);
    }
    for (i = 0; i < 13; i++)
      nib[i] = (int)((m >> ((12 - i) * 4)) & 0xf);
    nnib = 13;
  }

  if (fv->m != 0 && prec >= 0) {
    /* round the nibble string to prec digits, half-to-even */
    int up = 0;
    if (prec < nnib) {
      int nx = nib[prec];
      if (nx > 8) {
        up = 1;
      } else if (nx == 8) {
        int any = 0;
        for (i = prec + 1; i < nnib; i++)
          if (nib[i]) {
            any = 1;
            break;
          }
        if (any)
          up = 1;
        else
          up = prec > 0 ? (nib[prec - 1] & 1) : (lead & 1);
      }
    }
    if (up) {
      for (i = prec - 1; i >= 0; i--) {
        if (nib[i] < 15) {
          nib[i]++;
          break;
        }
        nib[i] = 0;
      }
      if (i < 0) {
        /* carry into the lead digit: 0xf.fff.. -> 0x10.000.. (X keeps
         * its value; 0x10.000 * 2^X == 16 * 2^X) */
        lead++;
      }
    }
    for (i = nnib; i < prec && i < 24; i++)
      nib[i] = 0;
    nnib = prec < 24 ? prec : 24;
  } else if (fv->m != 0) {
    /* default: strip trailing zero nibbles */
    while (nnib > 0 && nib[nnib - 1] == 0)
      nnib--;
  }

  body[p++] = '0';
  body[p++] = upper ? 'X' : 'x';
  if (lead >= 16) { /* rounding carry: 0xf.fff -> 0x10.000 */
    body[p++] = '1';
    body[p++] = '0';
  } else {
    body[p++] = hex[lead];
  }
  if (nnib > 0 || alt) {
    body[p++] = '.';
    for (i = 0; i < nnib; i++)
      body[p++] = hex[nib[i]];
  }
  body[p++] = upper ? 'P' : 'p';
  if (X < 0) {
    body[p++] = '-';
    X = -X;
  } else {
    body[p++] = '+';
  }
  /* %a exponents are not zero-padded (glibc: p-4, p+16, p+996, p-1022) */
  {
    char digs[6];
    int nd = 0;
    do {
      digs[nd++] = (char)('0' + X % 10);
      X /= 10;
    } while (X);
    while (nd)
      body[p++] = digs[--nd];
  }
  return p;
}

/* ------------------------------------------------------------------ */
/* UTF-8 encoding                                                      */

static int utf8_enc(unsigned int cp, char *buf) {
  if (cp < 0x80) {
    buf[0] = (char)cp;
    return 1;
  }
  if (cp < 0x800) {
    buf[0] = (char)(0xC0 | (cp >> 6));
    buf[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp < 0x10000) {
    buf[0] = (char)(0xE0 | (cp >> 12));
    buf[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    buf[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
  }
  if (cp < 0x110000) {
    buf[0] = (char)(0xF0 | (cp >> 18));
    buf[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    buf[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    buf[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
  }
  return 0;
}

/* ------------------------------------------------------------------ */
/* the core                                                           */

/* Annex K runtime-constraint reporting for the strict core.  The handler is
 * called exactly once per call: the first violation stops all output. */
static void report_violation(emitter *e, const char *what) {
  if (e->violated)
    return;
  e->violated = 1;
  __c23_constraint_violation(what, NULL, EINVAL);
}

static int vformat_impl(void (*out)(void *ctx, const char *s, size_t n),
                        void *ctx, const char *fmt, va_list ap, int strict) {
  emitter e;
  const char *p = fmt;

  e.out = out;
  e.ctx = ctx;
  e.n = 0;
  e.strict = strict;
  e.violated = 0;

  while (*p) {
    int fl_minus = 0, fl_plus = 0, fl_space = 0, fl_hash = 0, fl_zero = 0;
    int width = 0, prec = -1, len = L_INT;
    const char *q;

    if (*p != '%') {
      q = p;
      while (*q && *q != '%')
        q++;
      emit(&e, p, (size_t)(q - p));
      p = q;
      continue;
    }
    q = p + 1;

    /* flags */
    for (;; q++) {
      if (*q == '-')
        fl_minus = 1;
      else if (*q == '+')
        fl_plus = 1;
      else if (*q == ' ')
        fl_space = 1;
      else if (*q == '#')
        fl_hash = 1;
      else if (*q == '0')
        fl_zero = 1;
      else
        break;
    }
    /* width */
    if (*q == '*') {
      width = va_arg(ap, int);
      if (width < 0) {
        fl_minus = 1;
        width = -width;
      }
      q++;
    } else {
      while (*q >= '0' && *q <= '9')
        width = width * 10 + (*q++ - '0');
    }
    /* precision */
    if (*q == '.') {
      q++;
      if (*q == '*') {
        prec = va_arg(ap, int);
        if (prec < 0)
          prec = -1;
        q++;
      } else {
        prec = 0;
        while (*q >= '0' && *q <= '9')
          prec = prec * 10 + (*q++ - '0');
      }
    }
    /* length modifier */
    if (*q == 'h') {
      q++;
      if (*q == 'h') {
        len = L_CHAR;
        q++;
      } else
        len = L_SHORT;
    } else if (*q == 'l') {
      q++;
      if (*q == 'l') {
        len = L_LLONG;
        q++;
      } else
        len = L_LONG;
    } else if (*q == 'j')
      len = L_INTMAX, q++;
    else if (*q == 'z')
      len = L_SIZE, q++;
    else if (*q == 't')
      len = L_PTRDIFF, q++;
    else if (*q == 'L')
      len = L_LDOUBLE, q++;
    else if (*q == 'H')
      len = L_DEC32, q++;
    else if (*q == 'D') {
      if (q[1] == 'D') {
        len = L_DEC128;
        q += 2;
      } else
        len = L_DEC64, q++;
    } else if (*q == 'w') {
      q++;
      if (*q == 'f') {
        q++;
        if (*q == '8')
          len = L_WF8, q++;
        else if (*q == '1')
          len = L_WF16, q += 2;
        else if (*q == '3')
          len = L_WF32, q += 2;
        else if (*q == '6')
          len = L_WF64, q += 2;
      } else if (*q == '8')
        len = L_W8, q++;
      else if (*q == '1')
        len = L_W16, q += 2;
      else if (*q == '3')
        len = L_W32, q += 2;
      else if (*q == '6')
        len = L_W64, q += 2;
    }

    {
      char c = *q;
      if (c == 0)
        break; /* malformed trailing '%' */
      q++;

      if (c == '%') {
        emit(&e, "%", 1);
      } else if (c == 'd' || c == 'i') {
        long long v = read_sint(ap, len);
        unsigned long long a = (v < 0) ? -(unsigned long long)v : (unsigned long long)v;
        char digs[24];
        int nd = utoa_base(a, 10, digs);
        int zeros = 0, sign = 0, total;
        char sg = 0;
        if (v < 0)
          sg = '-';
        else if (fl_plus)
          sg = '+';
        else if (fl_space)
          sg = ' ';
        sign = sg ? 1 : 0;
        if (prec == 0 && v == 0)
          nd = 0;
        if (nd < prec)
          zeros = prec - nd;
        total = sign + zeros + nd;
        if (!fl_minus && !(fl_zero && prec < 0 && width > total))
          emit_pad(&e, ' ', width - total);
        if (sg)
          emit(&e, &sg, 1);
        if (fl_zero && !fl_minus && prec < 0 && width > total)
          emit_pad(&e, '0', width - total);
        emit_pad(&e, '0', zeros);
        emit(&e, digs, (size_t)nd);
        if (fl_minus)
          emit_pad(&e, ' ', width - total);
      } else if (c == 'u' || c == 'o' || c == 'x' || c == 'X' || c == 'b' ||
                 c == 'B') {
        unsigned long long v = read_uint(ap, len);
        int base = (c == 'u') ? 10 : (c == 'o') ? 8 : (c == 'x' || c == 'X') ? 16 : 2;
        char digs[70];
        int nd = utoa_base(v, base, digs), zeros = 0, plen = 0, total, i;
        char pre[4];
        if (c == 'X')
          for (i = 0; i < nd; i++)
            if (digs[i] >= 'a' && digs[i] <= 'f')
              digs[i] = (char)(digs[i] - 'a' + 'A');
        if (prec == 0 && v == 0)
          nd = 0;
        if (c == 'o' && fl_hash) {
          if (v == 0) {
            if (prec < 1)
              prec = 1;
          } else if (prec < nd + 1) {
            prec = nd + 1;
          }
        }
        if (fl_hash && v != 0) {
          if (c == 'x') {
            pre[plen++] = '0';
            pre[plen++] = 'x';
          } else if (c == 'X') {
            pre[plen++] = '0';
            pre[plen++] = 'X';
          } else if (c == 'b') {
            pre[plen++] = '0';
            pre[plen++] = 'b';
          } else if (c == 'B') {
            pre[plen++] = '0';
            pre[plen++] = 'B';
          }
        }
        if (nd < prec)
          zeros = prec - nd;
        total = plen + zeros + nd;
        if (!fl_minus && !(fl_zero && prec < 0 && width > total))
          emit_pad(&e, ' ', width - total);
        emit(&e, pre, (size_t)plen);
        if (fl_zero && !fl_minus && prec < 0 && width > total)
          emit_pad(&e, '0', width - total);
        emit_pad(&e, '0', zeros);
        emit(&e, digs, (size_t)nd);
        if (fl_minus)
          emit_pad(&e, ' ', width - total);
      } else if (c == 'c') {
        if (len == L_LONG) {
          /* %lc: wint_t -> UTF-8 */
          char ub[4];
          int nb = utf8_enc((unsigned int)va_arg(ap, wint_t), ub);
          if (nb == 0)
            nb = 1, ub[0] = '?';
          if (!fl_minus)
            emit_pad(&e, ' ', width - nb);
          emit(&e, ub, (size_t)nb);
          if (fl_minus)
            emit_pad(&e, ' ', width - nb);
        } else {
          char ch = (char)(unsigned char)va_arg(ap, int);
          if (!fl_minus)
            emit_pad(&e, ' ', width - 1);
          emit(&e, &ch, 1);
          if (fl_minus)
            emit_pad(&e, ' ', width - 1);
        }
      } else if (c == 's') {
        if (len == L_LONG) {
          /* %ls: wchar_t* -> UTF-8 */
          const wchar_t *ws = va_arg(ap, const wchar_t *);
          char ub[4];
          int total = 0, i, emitted = 0;
          if (e.strict && !ws) {
            report_violation(&e, "printf_s: null wide-string argument for %ls");
            return -1;
          }
          if (!ws) {
            const char *ns = "(null)";
            int l = c_strlen(ns);
            if (!fl_minus)
              emit_pad(&e, ' ', width - l);
            emit(&e, ns, (size_t)l);
            if (fl_minus)
              emit_pad(&e, ' ', width - l);
          } else {
            for (i = 0; ws[i]; i++) {
              int nb = utf8_enc((unsigned int)ws[i], ub);
              if (nb == 0)
                nb = 1;
              if (prec >= 0 && total + nb > prec)
                break;
              total += nb;
            }
            if (!fl_minus)
              emit_pad(&e, ' ', width - total);
            for (i = 0; ws[i] && emitted < total; i++) {
              int nb = utf8_enc((unsigned int)ws[i], ub);
              if (nb == 0)
                nb = 1;
              emit(&e, ub, (size_t)nb);
              emitted += nb;
            }
            if (fl_minus)
              emit_pad(&e, ' ', width - total);
          }
        } else {
          const char *s = va_arg(ap, const char *);
          int l;
          if (e.strict && !s) {
            report_violation(&e, "printf_s: null string argument for %s");
            return -1;
          }
          if (!s)
            s = "(null)";
          l = c_strlen(s);
          if (prec >= 0 && prec < l)
            l = prec;
          if (!fl_minus)
            emit_pad(&e, ' ', width - l);
          emit(&e, s, (size_t)l);
          if (fl_minus)
            emit_pad(&e, ' ', width - l);
        }
      } else if (c == 'p') {
        void *vp = va_arg(ap, void *);
        if (vp == 0) {
          const char *nil = "(nil)";
          if (!fl_minus)
            emit_pad(&e, ' ', width - 5);
          emit(&e, nil, 5);
          if (fl_minus)
            emit_pad(&e, ' ', width - 5);
        } else {
          char digs[24];
          int nd = utoa_base((unsigned long long)(size_t)vp, 16, digs);
          char pre[2];
          int total;
          pre[0] = '0';
          pre[1] = 'x';
          total = 2 + nd;
          if (!fl_minus)
            emit_pad(&e, ' ', width - total);
          emit(&e, pre, 2);
          emit(&e, digs, (size_t)nd);
          if (fl_minus)
            emit_pad(&e, ' ', width - total);
        }
      } else if (c == 'n') {
        unsigned long long cnt = e.n;
        if (e.strict) {
          report_violation(&e, "printf_s: %n specifier in format string");
          return -1;
        }
        void *ptr = va_arg(ap, void *);
        switch (len) {
        case L_CHAR:
          *(signed char *)ptr = (signed char)cnt;
          break;
        case L_SHORT:
          *(short *)ptr = (short)cnt;
          break;
        case L_LONG:
          *(long *)ptr = (long)cnt;
          break;
        case L_LLONG:
          *(long long *)ptr = (long long)cnt;
          break;
        case L_SIZE:
          *(size_t *)ptr = (size_t)cnt;
          break;
        case L_PTRDIFF:
          *(ptrdiff_t *)ptr = (ptrdiff_t)cnt;
          break;
        case L_INTMAX:
          *(intmax_t *)ptr = (intmax_t)cnt;
          break;
        default:
          *(int *)ptr = (int)cnt;
          break;
        }
      } else if (c == 'a' || c == 'A' || c == 'e' || c == 'E' || c == 'f' ||
                 c == 'F' || c == 'g' || c == 'G') {
        long double ld;
        fval fv;
        char body[FBUF];
        char sg = 0;
        int bl, sign, total, upper = (c >= 'A' && c <= 'Z');
        char conv = upper ? (char)(c - 'A' + 'a') : c;

          int kind, neg, ptype = 0;
          __c23_dfp_info_t info;
          if (len == L_DEC32 || len == L_DEC64 || len == L_DEC128) {
            ptype = (len == L_DEC32) ? 7 : (len == L_DEC64) ? 16 : 34;
#ifdef __DEC32_MANT_DIG__
            if (len == L_DEC32) {
              _Decimal32 dv = va_arg(ap, _Decimal32);
              unsigned b32;
              dfp_cpy(&b32, &dv, sizeof b32);
              __c23_bid32_decode(&info, b32);
            } else if (len == L_DEC64) {
              _Decimal64 dv = va_arg(ap, _Decimal64);
              __c23_bid64_t b64;
              dfp_cpy(&b64, &dv, sizeof b64);
              __c23_bid64_decode(&info, b64);
            } else {
              /* _Decimal128 is a 16-byte SSE-class variadic argument; the
                 compiler's own va_arg mis-addresses it here, so fetch it
                 through the shared helper (dfp/stdio/dfp_arg.c).  ap is
                 already the decayed save-area pointer. */
              __c23_bid128_t b128;
              __dfp_va_arg128(ap, &b128);
              __c23_bid128_decode(&info, &b128);
            }
#else
            info.cls = 0;
            info.sign = 0;
            info.canonical = 1;
            info.digits[0] = '0';
            info.ndigits = 1;
            info.exp = 0;
#endif
            kind = (info.cls >= 2) ? (info.cls == 2 ? 1 : 2) : 0;
            neg = info.sign;
            if (!kind) {
              bl = __c23_dfp_format(body, FBUF, &info, conv, prec, fl_hash,
                                    upper, ptype);
              if (neg)
                sg = '-';
              else if (fl_plus)
                sg = '+';
              else if (fl_space)
                sg = ' ';
              sign = sg ? 1 : 0;
            }
          } else {
            if (len == L_LDOUBLE)
              ld = va_arg(ap, long double);
            else
              ld = (long double)va_arg(ap, double);
            fval_load(&fv, ld, len == L_LDOUBLE);
            if (fv.kind) {
              kind = fv.kind;
              neg = fv.neg;
            } else {
              kind = 0;
              neg = fv.neg;
              if (fv.neg)
                sg = '-';
              else if (fl_plus)
                sg = '+';
              else if (fl_space)
                sg = ' ';
              sign = sg ? 1 : 0;
              if (conv == 'a') {
                int hprec = (prec < 0) ? -1 : (prec > 24 ? 24 : prec);
                bl = fmt_float_hex(&fv, upper, hprec, fl_hash, body);
              } else {
                int dprec = (prec < 0) ? 6 : (prec > MAX_PREC ? MAX_PREC : prec);
                bl = fmt_float_dec(&fv, conv, dprec, fl_hash, upper, body);
              }
            }
          }

          if (kind == 1 || kind == 2) {
            /* inf / nan */
            const char *w = (kind == 1) ? "inf" : "nan";
            char tmp[4];
            int i;
            if (neg)
              sg = '-';
            else if (fl_plus)
              sg = '+';
            else if (fl_space)
              sg = ' ';
            for (i = 0; i < 3; i++)
              tmp[i] = upper ? (char)(w[i] - 'a' + 'A') : w[i];
            total = (sg ? 1 : 0) + 3;
            if (!fl_minus)
              emit_pad(&e, ' ', width - total);
            if (sg)
              emit(&e, &sg, 1);
            emit(&e, tmp, 3);
            if (fl_minus)
              emit_pad(&e, ' ', width - total);
          } else {
            {
              /* "0x" belongs before the zero padding */
              int hexp = (conv == 'a' && bl >= 2 && body[1] == 'x') ? 2 : 0;
              total = sign + bl;
              if (!fl_minus && !(fl_zero && width > total))
                emit_pad(&e, ' ', width - total);
              if (sg)
                emit(&e, &sg, 1);
              if (hexp)
                emit(&e, body, 2);
              if (fl_zero && !fl_minus && width > total)
                emit_pad(&e, '0', width - total);
              emit(&e, body + hexp, (size_t)(bl - hexp));
              if (fl_minus)
                emit_pad(&e, ' ', width - total);
            }
          }
      } else {
        /* unknown conversion: emit it verbatim */
        emit(&e, "%", 1);
        emit(&e, &c, 1);
      }
    }
    p = q;
  }
  if (e.n > 0x7fffffffULL)
    return -1;
  return (int)e.n;
}

/* Annex K entry points.  __c23_vformat keeps the historical (non-strict)
 * behavior of the printf family; __c23_vformat_s runs the same core in
 * strict mode where %n in the format or a null %s/%ls argument is a
 * runtime-constraint violation (K.3.5.3.1/K.3.5.4.1). */
int __c23_vformat(void (*out)(void *ctx, const char *s, size_t n),
                  void *ctx, const char *fmt, va_list ap) {
  return vformat_impl(out, ctx, fmt, ap, 0);
}

int __c23_vformat_s(void (*out)(void *ctx, const char *s, size_t n),
                    void *ctx, const char *fmt, va_list ap) {
  return vformat_impl(out, ctx, fmt, ap, 1);
}
