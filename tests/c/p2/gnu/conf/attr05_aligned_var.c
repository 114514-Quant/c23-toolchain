// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

static __attribute__((aligned(64))) char buf[3];
static __attribute__((aligned(16))) int ival;

int main(void) {
  printf("%d\n", (int)(((unsigned long)buf & 63UL) == 0));
  printf("%d\n", (int)(((unsigned long)&ival & 15UL) == 0));
  printf("%zu\n", sizeof buf);
  return 0;
}
