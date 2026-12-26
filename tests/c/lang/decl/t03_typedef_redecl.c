// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int T;
typedef int T; /* redeclaration of the same typedef name is allowed */
int main(void) {
  T x = 3;
  printf("%d\n", x);
  return 0;
}
