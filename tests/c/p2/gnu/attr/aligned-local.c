// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
int main(void) {
  __attribute__((aligned(16))) char buf[8] = {0};
  buf[0] = 'x';
  unsigned long a = (unsigned long)(void *)buf;
  printf("%c %d\n", buf[0], (int)(a % 16 == 0));
  return 0;
}
