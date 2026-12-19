// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: each standard attribute may be spelled with leading and trailing
// underscores around the attribute name.
// ORACLE: any
#include <stdio.h>
[[__deprecated__]] int f(void) { return 1; }
[[__nodiscard__]] int g(void) { return 2; }
int main(void) {
  [[__maybe_unused__]] int u = 3;
  printf("%d %d %d\n", f(), g(), u);
  return 0;
}
