// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int A;
typedef A B;
typedef B C;
int main(void) {
  C x = 5;
  B y = 6;
  A z = x + y;
  printf("%d\n", z);
  return 0;
}
