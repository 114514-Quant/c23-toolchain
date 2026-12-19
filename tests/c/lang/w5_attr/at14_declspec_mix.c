// FEATURES: lang.decl.attributes
// MODE: run
// C23 6.7.13: an attribute-specifier may appear at the start of a declaration,
// between declaration specifiers and the declarator, and after a declarator.
#include <stdio.h>
[[deprecated]] int a = 1;
int [[maybe_unused]] b = 2;
int c [[deprecated]] = 3;
int main(void) {
  printf("%d %d %d\n", a, b, c);
  return 0;
}
