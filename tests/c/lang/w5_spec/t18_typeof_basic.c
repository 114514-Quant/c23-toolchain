// MODE: run
// FEATURES: lang.decl.typeof
// C23 6.7.2.5p3: typeof(x) has the type of the expression x
#include <stdio.h>
int main(void) {
  int x = 42;
  typeof(x) y = x + 1;
  printf("%d\n", y);
  printf("%zu\n", sizeof(typeof(y)));
  return 0;
}
