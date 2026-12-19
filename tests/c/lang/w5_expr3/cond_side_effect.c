// FEATURES: lang.expr.conditional
// ORACLE: any
/* only the chosen branch is evaluated */
#include <stdio.h>
static int ac, bc;
static int fa(void) { ac++; return 1; }
static int fb(void) { bc++; return 2; }
int main(void) {
  int r = fa() ? fa() : fb();
  printf("%d %d %d\n", r, ac, bc);
  r = 0 ? fa() : fb();
  printf("%d %d %d\n", r, ac, bc);
  return 0;
}
