// FEATURES: lang.type.enum-fixed lang.decl.enum lang.expr.sizeof lang.decl.alignof
// MODE: run
// ORACLE: gcc
// enum with a fixed underlying type: same size/alignment as the underlying
// type, and the enumerators have the underlying type.
#include <stdio.h>

enum E : unsigned char { A = 0, B = 200 };

int main(void) {
  printf("%zu %zu\n", sizeof(enum E), _Alignof(enum E));
  printf("%zu\n", sizeof(B));
  printf("%d\n", _Generic(B, unsigned char: 1, default: 0));
  enum E e = B;
  printf("%d\n", e == 200);
  unsigned char uc = B;
  printf("%d\n", uc);
  enum E e2 = 44;
  printf("%d\n", (int)e2);
  printf("%d\n", A);
  return 0;
}
