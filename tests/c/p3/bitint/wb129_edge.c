// FEATURES: lang.type.bitint lang.expr.arith
// MODE: run
// ORACLE: none
// _BitInt(129) extremes: signed min/max and unsigned wraparound.
#include <stdio.h>
int main(void) {
  _BitInt(129) mx = 0xffffffffffffffffffffffffffffffffwb;      /* 2^128-1 */
  _BitInt(129) mn = -0x100000000000000000000000000000000wb;    /* -2^128 */
  printf("mx %d\n", mx > 0);
  printf("mn %d\n", mn < 0);
  printf("sum %d\n", mx + mn == -1);
  unsigned _BitInt(129) u = 0x1ffffffffffffffffffffffffffffffffuwb;  /* 2^129-1 */
  unsigned _BitInt(129) w = u + 1;                             /* wraps to 0 */
  printf("wrap %d\n", w == 0);
  printf("u1 %llu\n", (unsigned long long)u);
  printf("u2 %llu\n", (unsigned long long)(u >> 64));
  printf("u3 %llu\n", (unsigned long long)(u >> 128));
  return 0;
}
// env: U = (1 << 129) - 1
// gen: "mx %d" % (1 if (1 << 128) - 1 > 0 else 0)
// gen: "mn %d" % (1 if -(1 << 128) < 0 else 0)
// gen: "sum %d" % (1 if (1 << 128) - 1 + -(1 << 128) == -1 else 0)
// gen: "wrap %d" % (1 if (U + 1) % (1 << 129) == 0 else 0)
// gen: "u1 %llu" % u(U)
// gen: "u2 %llu" % u(U >> 64)
// gen: "u3 %llu" % u(U >> 128)
