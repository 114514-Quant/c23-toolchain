// FEATURES: lang.decl.static-local
// A static local in a branch exists (initialized) even before the branch runs.
#include <stdio.h>
int hit(int on) {
  if (on) { static int s = 7; return ++s; }
  return 0;
}
int main(void) {
  int a = hit(0);
  int b = hit(1);
  int c = hit(1);
  int d = hit(0);
  printf("%d %d %d %d\n", a, b, c, d);
  return 0;
}
