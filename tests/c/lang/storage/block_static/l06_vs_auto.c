// FEATURES: lang.decl.static-local
// An automatic object resets on every call; a static one persists.
#include <stdio.h>
int pair(void) { int auto_v = 0; static int stat_v = 0; auto_v++; stat_v++; return auto_v * 100 + stat_v; }
int main(void) {
  int a = pair();
  int b = pair();
  int c = pair();
  printf("%d %d %d\n", a, b, c);
  return 0;
}
