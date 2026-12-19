// FEATURES: lang.gnu.attr-weak lang.gnu.attribute
// MODE: run
#include <stdio.h>
extern int missing __attribute__((weak));
int main(void) {
  int *p = &missing;
  printf("%d\n", p == 0);
  return 0;
}
