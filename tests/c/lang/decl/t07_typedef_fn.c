// FEATURES: lang.decl.typedef lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
typedef int fn_t(int);
static int triple(int x) { return 3 * x; }
int main(void) {
  fn_t *fp = triple;
  printf("%d\n", fp(14));
  return 0;
}
