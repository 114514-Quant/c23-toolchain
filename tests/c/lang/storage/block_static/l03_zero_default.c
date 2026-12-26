// FEATURES: lang.decl.static-local lang.init.zero-fill
// A block-scope static object without an initializer starts at zero.
#include <stdio.h>
int f(void) { static int z; z += 2; return z; }
int main(void) {
  int a = f();
  int b = f();
  printf("%d %d\n", a, b);
  return 0;
}
