// FEATURES: lang.gnu.attribute lang.gnu.attr-weak
// MODE: run
#include <stdio.h>
int gv = 5;
extern int alias_gv __attribute__((alias("gv")));
int main(void) {
  printf("%d %d\n", gv, alias_gv);
  return 0;
}
