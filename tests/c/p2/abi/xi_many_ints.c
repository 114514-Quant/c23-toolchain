// p2/abi/xi_many_ints: 10 integer args (4 on the stack), clang callee
// FEATURES: lang.func.many-args
// FILES: aux/xi_many_ints.s
#include <stdio.h>
extern long isum(long a, long b, long c, long d, long e, long f,
                 long g, long h, long i, long j);
int main(void) {
  long r = isum(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
  printf("%ld %d\n", r, r == 385);
  return 0;
}
