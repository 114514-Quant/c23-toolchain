// FEATURES: lang.decl.attributes
// MODE: run
// C23 6.7.13: an attribute-list may hold several attributes, and a declaration
// may carry several attribute-specifier prefixes.
// ORACLE: run
#include <stdio.h>
[[deprecated, nodiscard]] int f(void) { return 1; }
[[__deprecated__]] [[__nodiscard__]] int g(void) { return 2; }
int main(void) {
  printf("%d %d\n", f(), g());
  return 0;
}
