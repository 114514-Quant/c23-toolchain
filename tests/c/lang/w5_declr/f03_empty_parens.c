// FEATURES: lang.decl.empty-parens
// ORACLE: any
#include <stdio.h>
/* C23: f() in a declaration means f(void) */
static int f();
static int f(void) { return 42; }
int main(void) {
  printf("%d\n", f());
  return 0;
}
