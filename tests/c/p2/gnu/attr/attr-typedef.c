// FEATURES: lang.gnu.attribute
// MODE: run
#include <stdio.h>
typedef int __attribute__((unused)) ti;
typedef __attribute__((unused)) char tc;
int main(void) {
  ti x = 3; tc y = 4;
  printf("%d %d\n", x, y);
  return 0;
}
