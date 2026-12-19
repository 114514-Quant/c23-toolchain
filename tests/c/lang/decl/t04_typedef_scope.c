// FEATURES: lang.decl.typedef lang.stmt.compound-scope
// ORACLE: any
#include <stdio.h>
int main(void) {
  typedef int T;
  T a = 1;
  printf("%d\n", a);
  {
    typedef double T;
    T b = 2.75;
    printf("%d\n", (int)b);
  }
  T c = 3;
  printf("%d\n", c);
  return 0;
}
