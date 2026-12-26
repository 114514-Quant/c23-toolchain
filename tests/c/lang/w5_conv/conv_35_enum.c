// FEATURES: lang.type.enum-fixed
// MODE: run
// ORACLE: any
// 6.3.1.1: enumeration constants have type int
#include <stdio.h>
enum E { E1 = 10, E2 = 20 };
int main(void) {
  printf("%d\n", E1 + E2);
  printf("%zu\n", sizeof(E1 + 0));
  enum E e = E2;
  printf("%d\n", e + 1);
  printf("%d\n", e > E1);
  return 0;
}
