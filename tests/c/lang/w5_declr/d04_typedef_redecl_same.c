// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int T;
typedef int T; /* C23: same-type redefinition is allowed */
typedef int T;
int main(void) {
  T x = 42;
  printf("%d\n", x);
  return 0;
}
