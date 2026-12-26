// adler32.c -- the Adler-32 rolling checksum with incremental updates.
//
// Computes the checksum of several inputs, checks the published check
// values, and demonstrates that feeding the data in chunks produces
// exactly the same digest as one whole-buffer pass.

// FEATURES: lang.prog.numeric lang.expr.arith lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

#define ADLER_BASE 65521u

typedef struct {
  unsigned a;
  unsigned b;
} AdlerState;

static void adler_init(AdlerState *s) {
  s->a = 1;
  s->b = 0;
}

static void adler_update(AdlerState *s, const unsigned char *p, size_t n) {
  unsigned a = s->a, b = s->b;
  for (size_t i = 0; i < n; i++) {
    a += p[i];
    if (a >= ADLER_BASE)
      a -= ADLER_BASE;
    b += a;
    if (b >= ADLER_BASE)
      b -= ADLER_BASE;
  }
  s->a = a;
  s->b = b;
}

static unsigned adler_final(const AdlerState *s) {
  return (s->b << 16) | s->a;
}

static unsigned adler32_buf(const unsigned char *p, size_t n) {
  AdlerState s;
  adler_init(&s);
  adler_update(&s, p, n);
  return adler_final(&s);
}

static unsigned adler32_str(const char *s) {
  return adler32_buf((const unsigned char *)s, strlen(s));
}

struct adler_case {
  const char *input;
  unsigned want;
};

int main(void) {
  static const struct adler_case cases[] = {
      {"", 0x00000001u},
      {"a", 0x00620062u},
      {"abc", 0x024D0127u},
      {"Wikipedia", 0x11E60398u},
      {"message digest", 0x29750586u},
  };
  int nc = (int)(sizeof cases / sizeof cases[0]);
  int ok = 0;
  printf("adler32 check values\n");
  for (int i = 0; i < nc; i++) {
    unsigned got = adler32_str(cases[i].input);
    int good = (got == cases[i].want);
    printf("  %-16s %08X  %s\n",
           strlen(cases[i].input) ? cases[i].input : "(empty)", got,
           good ? "ok" : "BAD");
    if (good)
      ok++;
  }
  printf("adler32: %d/%d check values correct\n", ok, nc);

  /* chunked update must match the one-shot digest */
  const char *doc = "the adler32 checksum processes data through two running "
                    "sums modulo 65521 and folds every byte into both";
  size_t dn = strlen(doc);
  unsigned whole = adler32_buf((const unsigned char *)doc, dn);
  AdlerState st;
  adler_init(&st);
  for (size_t off = 0; off < dn; off += 7) {
    size_t chunk = dn - off < 7 ? dn - off : 7;
    adler_update(&st, (const unsigned char *)doc + off,
                 chunk);
  }
  unsigned chunked = adler_final(&st);
  printf("chunked: whole %08X, chunks of 7 %08X, %s\n", whole, chunked,
         whole == chunked ? "match" : "MISMATCH");

  /* a single byte changes the digest in a visible way */
  unsigned d1 = adler32_str("codec");
  unsigned d2 = adler32_str("codeC");
  printf("codec %08X vs codeC %08X, differ: %s\n", d1, d2, d1 != d2 ? "yes" : "no");

  int all = (ok == nc) && (whole == chunked) && (d1 != d2);
  printf("adler32: %s\n", all ? "all checks passed" : "FAILURES PRESENT");
  return all ? 0 : 1;
}
