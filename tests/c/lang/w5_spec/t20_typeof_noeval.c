// MODE: run
// FEATURES: lang.decl.typeof
// C23 6.7.2.5p3: the expression in typeof is not evaluated
#include <stdio.h>
int calls = 0;
int side(void) { return ++calls; }
int main(void) {
  typeof(side()) x = 0;
  printf("%d\n", calls);
  printf("%d\n", x);
  return 0;
}
