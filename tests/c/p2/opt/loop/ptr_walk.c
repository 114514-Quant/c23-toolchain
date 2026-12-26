// p2/opt/loop/ptr_walk: pointer traversal in loops — summing via a walking
// pointer, copying with *d++ = *s++, a reverse walk, and pointer subtraction.
// FEATURES: lang.expr.pointer-arith lang.expr.addr-deref lang.stmt.while lang.stmt.for
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static int src[8] = { 10, 20, 30, 40, 50, 60, 70, 80 };
static int dst[8];

int main(void) {
  int sum = 0;
  const int *p = src, *end = src + 8;
  while (p != end) {
    sum += *p;
    p++;
  }

  int *d = dst;
  const int *q = src;
  while (q != src + 8)
    *d++ = *q++;

  int rsum = 0;
  const int *r = dst + 8;
  while (r > dst) { /* reverse walk, never forms dst-1 */
    r--;
    rsum += *r;
  }

  long ndiff = (long)(src + 5 - src);
  long ddiff = (long)(d - dst);

  printf("%d %d %ld %ld\n", sum, rsum, ndiff, ddiff);
  for (int i = 0; i < 8; i++)
    printf("%d ", dst[i]);
  printf("\n");
  return 0;
}
