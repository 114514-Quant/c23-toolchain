// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: [[maybe_unused]] on objects and parameters; unused ones are not diagnosed.
// ORACLE: any
#include <stdio.h>
int f([[maybe_unused]] int a, int b) { return b * 3; }
int main(void) {
  [[maybe_unused]] int unused_local = 9;
  [[maybe_unused]] static int unused_static = 4;
  printf("%d\n", f(1, 5));
  return 0;
}
