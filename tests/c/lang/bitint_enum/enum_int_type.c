// FEATURES: lang.type.enum-underlying lang.decl.enum lang.expr.generic
// MODE: run
// ORACLE: any
// For an enum without a fixed underlying type the enumerators have type int
// and cover the full int range.
#include <stdio.h>

enum E { A = 2147483647, B = -2147483647 };

int main(void) {
  printf("%d\n", _Generic(A, int: 1, default: 0));
  printf("%d\n", (int)sizeof(A + 0));
  printf("%d %d\n", A, B);
  printf("%d\n", A + B);        // int arithmetic: 0
  printf("%d\n", B + A);
  enum E e = A;
  printf("%d %d\n", e == A, (int)sizeof(e + 0));
  printf("%d\n", e - 1);        // 2147483646
  return 0;
}
