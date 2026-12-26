// t11_many_args_mixed: eleven arguments mixing integers, doubles, pointers and a
// register struct; the caller keeps live values across the call and the callee
// combines every argument.
#include <stdio.h>
// FEATURES: lang.func.many-args lang.func.float-args lang.func.struct-arg
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
struct P { int x, y; };
static long combine(int a, long b, double c, int d, long e, double f,
                    int g, long h, double i, struct P p, int j) {
  return a + b + (long)(c * 10.0) + d + e + (long)(f * 100.0) + g + h
       + (long)(i * 1000.0) + (long)(p.x * 7 + p.y * 11) + j;
}
static long sum_ptr(const long *q, int n) {
  long s = 0;
  for (int i = 0; i < n; i++) s += q[i];
  return s;
}
int main(void) {
  long keep1 = 0x1234L, keep2 = 0x5678L;
  long arr[4] = {10, 20, 30, 40};
  struct P p = {3, 4};
  long r = combine(1, 2L, 1.5, 4, 5L, 0.25, 7, 8L, 0.125, p, 10);
  long s = sum_ptr(arr, 4);
  long u = keep1 * 3 + keep2 * 5 + r + s;
  printf("%ld %ld %ld\n", r, s, u);
  return 0;
}
