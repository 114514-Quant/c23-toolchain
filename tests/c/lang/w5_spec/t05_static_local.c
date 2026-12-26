// FEATURES: lang.decl.static-local
// C23 6.2.4p3: block-scope static objects keep their value between calls
#include <stdio.h>
int next(void) {
  static int n = 10;
  return n++;
}
int main(void) {
  printf("%d\n", next());
  printf("%d\n", next());
  printf("%d\n", next());
  printf("%d\n", next());
  return 0;
}
