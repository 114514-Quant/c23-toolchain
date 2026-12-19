// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int A;
typedef A B;
typedef B *C;
int main(void) {
  B b = 6;
  C p = &b;
  A a = *p * 7;
  printf("%d %d\n", a, *p);
  return 0;
}
