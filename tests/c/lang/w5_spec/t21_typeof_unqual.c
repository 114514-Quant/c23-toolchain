// MODE: run
// FEATURES: lang.decl.typeof-unqual
// C23 6.7.2.5p5: typeof_unqual removes all qualifiers
#include <stdio.h>
int main(void) {
  const int c = 5;
  typeof_unqual(c) m = 7;
  m = m + 1;
  printf("%d\n", m);
  printf("%zu\n", sizeof(typeof_unqual(c)));
  return 0;
}
