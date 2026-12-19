// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: attributes in a parameter list apply to the following parameter.
#include <stdio.h>
int add([[maybe_unused]] int tag, int a, int b) { return a + b; }
int main(void) {
  printf("%d\n", add(0, 20, 22));
  return 0;
}
