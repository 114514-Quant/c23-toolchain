// MODE: run
// FEATURES: lang.func.many-args lang.stmt.for
// More than six integer arguments: the overflow arguments travel on the caller's
// outgoing stack area, while live values across the call keep their registers.
#include <stdio.h>
static long f9(long a, long b, long c, long d, long e, long f,
               long g, long h, long i) {
  return a * 1 + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8 + i * 9;
}
int main(void) {
  long live1 = 12345, live2 = 6789;
  long acc = 0;
  for (long k = 0; k < 3; k++) {
    acc += f9(k + 1, k + 2, k + 3, k + 4, k + 5, k + 6, k + 7, k + 8, k + 9);
    acc += live1 * (k + 1);
    live2 += k;
  }
  printf("%ld %ld %ld\n", acc, live1, live2);
  return 0;
}
