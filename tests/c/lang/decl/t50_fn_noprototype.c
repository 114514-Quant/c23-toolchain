// FEATURES: lang.decl.empty-parens
// ORACLE: clang
#include <stdio.h>
static int f() { return 42; }
static int g();
static int g(void) { return 7; }
int main(void) {
  printf("%d %d\n", f(), g());
  return 0;
}
