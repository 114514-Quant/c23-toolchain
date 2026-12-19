// FEATURES: lang.decl.static-local
// Same-named static locals in different functions are distinct objects.
#include <stdio.h>
int fa(void) { static int s = 10; s += 1; return s; }
int fb(void) { static int s = 20; s += 2; return s; }
int main(void) {
  int a1 = fa(), b1 = fb(), a2 = fa(), b2 = fb();
  printf("%d %d %d %d\n", a1, b1, a2, b2);
  return 0;
}
