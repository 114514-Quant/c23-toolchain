// FEATURES: lang.decl.typedef lang.stmt.compound-scope
// ORACLE: any
#include <stdio.h>
typedef int T;
int main(void) {
  T a = 1;
  printf("%d\n", a);
  {
    int T = 7; /* an object hides the typedef name in the inner scope */
    printf("%d\n", T);
  }
  T c = 3;
  printf("%d\n", c);
  return 0;
}
