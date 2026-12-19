// p2/abi/xi_callee_mixed: clang callee, 7 ints + 10 doubles (stack args of both classes)
// FEATURES: lang.func.many-args lang.func.float-args
// FILES: aux/xi_mixed_stack.s
#include <stdio.h>
extern long m(long i1, long i2, long i3, long i4, long i5, long i6, long i7,
              double d1, double d2, double d3, double d4, double d5,
              double d6, double d7, double d8, double d9, double d10);
int main(void) {
  long r = m(1, 2, 3, 4, 5, 6, 7, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
  printf("%ld %d\n", r, r == 525);
  return 0;
}
