// ORACLE: any
// MODE: run
// CFLAGS: -O2
// FEATURES: lang.opt.o2 lang.expr.div-mod lang.expr.shift lang.type.unsigned-wrap lang.type.promotion
// Review: constant folding (and its UB guards) must agree with runtime evaluation:
// signed div/mod truncation, arithmetic vs logical shift, unsigned wraparound,
// integer promotions and mixed signed/unsigned comparisons.
#include <stdio.h>
#include <limits.h>
static int idiv(int a, int b) { return a / b; }
static int imod(int a, int b) { return a % b; }
static unsigned long udiv(unsigned long a, unsigned long b) { return a / b; }
int main(void) {
  printf("%d %d\n", idiv(-7, 2), imod(-7, 2));
  printf("%d %d\n", idiv(7, -2), imod(7, -2));
  printf("%d %d\n", -7 / 2, -7 % 2);
  printf("%d %d\n", -8 >> 1, -7 >> 1);
  printf("%d\n", (int)((unsigned)INT_MAX + 1u));
  printf("%u\n", 0xFFFFFFFFu / 16);
  printf("%u\n", 0xFFFFFFFFu % 7);
  printf("%lu\n", udiv(0xFFFFFFFFFFFFFFFFUL, 1000));
  printf("%d\n", 100000 * 100000);
  printf("%d\n", (int)(char)200 * 2);
  printf("%d %d\n", -1 < 1u, -1 < 1);
  printf("%u\n", 1u - 2u);
  printf("%d\n", 1 << 31 == INT_MIN);
  printf("%ld\n", 1L << 40);
  return 0;
}
