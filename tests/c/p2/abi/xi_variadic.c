// p2/abi/xi_variadic: clang-compiled variadic callee, c23cc caller sets %al
// FEATURES: lang.func.varargs lang.func.float-args
// FILES: aux/xi_variadic_callee.s
#include <stdio.h>
extern long vsum(int n, ...);
extern long vall(int n, ...);
int main(void) {
  long a = vsum(6, 1, 2.0, 3, 4.0, 5, 6.0);
  long b = vsum(10, 1, 2.0, 3, 4.0, 5, 6.0, 7, 8.0, 9, 10.0);
  long c = vall(3, 1.0, 2.0, 3.0);
  long d = vsum(3, 7, 8.0, 9);
  printf("%ld %ld %ld %ld %d\n", a, b, c, d, a + b + c + d == 106);
  return 0;
}
