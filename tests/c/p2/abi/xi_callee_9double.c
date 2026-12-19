// p2/abi/xi_callee_9double: clang-compiled callee, 9 double args (1 on the stack)
// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// FILES: aux/xi_callee_9double.s
#include <stdio.h>
extern double d9(double a1, double a2, double a3, double a4, double a5,
                 double a6, double a7, double a8, double a9);
int main(void) {
  double r1 = d9(1, 2, 3, 4, 5, 6, 7, 8, 9);
  double r2 = d9(9, 8, 7, 6, 5, 4, 3, 2, 1);
  printf("%d %d %d %d\n", (int)r1, r1 == 285.0, (int)r2, r2 == 165.0);
  return 0;
}
