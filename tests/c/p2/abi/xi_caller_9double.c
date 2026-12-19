// p2/abi/xi_caller_9double: c23cc callee, clang-compiled caller passes 9 doubles
// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// FILES: aux/xi_caller_9double.s
#include <stdio.h>
extern long run(void);
double d9(double a1, double a2, double a3, double a4, double a5,
          double a6, double a7, double a8, double a9) {
  return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 + a9 * 9;
}
int main(void) {
  long r = run();
  printf("%ld %d\n", r, r == 165285);
  return 0;
}
