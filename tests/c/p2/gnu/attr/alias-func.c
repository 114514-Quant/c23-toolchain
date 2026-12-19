// FEATURES: lang.gnu.attribute lang.gnu.attr-weak
// MODE: run
#include <stdio.h>
int target(void) { return 7; }
int aliasfn(void) __attribute__((alias("target")));
int main(void) {
  printf("%d %d\n", target(), aliasfn());
  return 0;
}
