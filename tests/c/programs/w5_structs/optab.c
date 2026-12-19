// FEATURES: lang.decl.struct lang.decl.func-ptr lang.decl.typedef lang.expr.member
// FEATURES: lang.func.func-pointer-call lang.init.array lang.init.designated
// FEATURES: lang.stmt.for lang.stmt.if lang.expr.arith lang.expr.bitwise
// MODE: run
// EXIT: 0
// ORACLE: any
/* Two dispatch tables driven by data: (1) a registry of named integer
 * operations behind a uniform function-pointer signature, applied to a fixed
 * input vector; (2) a unit-conversion table with rational factors, queried
 * directly and via one intermediate hop. */
#include <stdio.h>
#include <string.h>

typedef long (*IntFn)(long);

typedef struct {
  const char *name;
  IntFn fn;
  const char *desc;
} OpEntry;

static long op_abs(long x)        { return x < 0 ? -x : x; }
static long op_neg(long x)        { return -x; }
static long op_square(long x)     { return x * x; }
static long op_cube(long x)       { return x * x * x; }
static long op_digitsum(long x)   {
  long s = 0;
  unsigned long u = (unsigned long)(x < 0 ? -x : x);
  while (u) { s += (long)(u % 10); u /= 10; }
  return s;
}
static long op_revdigits(long x)  {
  unsigned long u = (unsigned long)(x < 0 ? -x : x), r = 0;
  while (u) { r = r * 10 + u % 10; u /= 10; }
  return (long)r;
}
static long op_popcount(long x)   {
  unsigned long u = (unsigned long)x;
  long n = 0;
  while (u) { u &= u - 1; n++; }
  return n;
}
static long op_collatz(long x)    {
  if (x < 2) return 1;
  return (x % 2 == 0) ? x / 2 : 3 * x + 1;
}

static const OpEntry OPS[] = {
    { "abs",   op_abs,       "absolute value" },
    { "neg",   op_neg,       "sign flip" },
    { "sq",    op_square,    "x squared" },
    { "cube",  op_cube,      "x cubed" },
    { "dsum",  op_digitsum,  "sum of decimal digits" },
    { "rev",   op_revdigits, "decimal digit reversal" },
    { "pop",   op_popcount,  "set bits" },
    { "colz",  op_collatz,   "one collatz step" },
};

static const long INPUTS[] = { -13, 0, 6, 27, 255, 1000 };

/* rational conversion factors: value * num / den */
typedef struct {
  const char *from, *to;
  long num, den;
} Conv;

static const Conv CONVS[] = {
    { "km",  "m",   1000, 1 },
    { "m",   "mm",  1000, 1 },
    { "mi",  "ft",  5280, 1 },
    { "ft",  "in",  12,   1 },
    { "day", "h",   24,   1 },
    { "h",   "min", 60,   1 },
    { "kg",  "g",   1000, 1 },
    { "t",   "kg",  1000, 1 },
};

static long conv_convert(const char *from, const char *to, long v, int *hops) {
  for (unsigned i = 0; i < sizeof CONVS / sizeof CONVS[0]; i++) {
    if (strcmp(CONVS[i].from, from) == 0 && strcmp(CONVS[i].to, to) == 0) {
      *hops = 1;
      return v * CONVS[i].num / CONVS[i].den;
    }
  }
  /* one intermediate hop */
  for (unsigned i = 0; i < sizeof CONVS / sizeof CONVS[0]; i++) {
    if (strcmp(CONVS[i].from, from) != 0) continue;
    const char *mid = CONVS[i].to;
    for (unsigned j = 0; j < sizeof CONVS / sizeof CONVS[0]; j++) {
      if (strcmp(CONVS[j].from, mid) == 0 && strcmp(CONVS[j].to, to) == 0) {
        *hops = 2;
        return v * CONVS[i].num * CONVS[j].num / (CONVS[i].den * CONVS[j].den);
      }
    }
  }
  *hops = 0;
  return 0;
}

int main(void) {
  printf("== op table (%zu entries) ==\n", sizeof OPS / sizeof OPS[0]);
  for (unsigned i = 0; i < sizeof OPS / sizeof OPS[0]; i++)
    printf("  %-4s %s\n", OPS[i].name, OPS[i].desc);

  for (unsigned v = 0; v < sizeof INPUTS / sizeof INPUTS[0]; v++) {
    long x = INPUTS[v];
    printf("input %ld:", x);
    for (unsigned i = 0; i < sizeof OPS / sizeof OPS[0]; i++)
      printf(" %s=%ld", OPS[i].name, OPS[i].fn(x));
    printf("\n");
  }

  /* apply two ops in sequence through the table: rev then dsum */
  printf("rev-then-dsum:");
  for (unsigned v = 0; v < sizeof INPUTS / sizeof INPUTS[0]; v++) {
    long x = INPUTS[v] < 0 ? -INPUTS[v] : INPUTS[v];
    printf(" %ld", OPS[5].fn(x));
    printf("->%ld", OPS[4].fn(OPS[5].fn(x)));
  }
  printf("\n");

  printf("== conversions ==\n");
  const char *pairs[][2] = {
      { "km", "m" }, { "mi", "in" }, { "day", "min" },
      { "t", "kg" }, { "kg", "mg" }, { "m", "km" },
  };
  long vals[] = { 3, 2, 1, 1, 1, 750 };
  for (unsigned k = 0; k < sizeof vals / sizeof vals[0]; k++) {
    int hops = 0;
    long r = conv_convert(pairs[k][0], pairs[k][1], vals[k], &hops);
    if (hops)
      printf("  %ld %s = %ld %s (%d hop%s)\n", vals[k], pairs[k][0], r,
             pairs[k][1], hops, hops == 1 ? "" : "s");
    else
      printf("  %ld %s -> %s: no route\n", vals[k], pairs[k][0], pairs[k][1]);
  }
  return 0;
}
