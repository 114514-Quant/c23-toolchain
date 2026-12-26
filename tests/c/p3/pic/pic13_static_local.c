// FEATURES: lang.decl.static-local
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int counter(void) { static int n = 0; n += 2; return n; }
int main(void) {
  int a = counter();
  int b = counter();
  int c = counter();
  printf("%d %d %d\n", a, b, c);
  return 0;
}
