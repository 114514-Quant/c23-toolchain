// FEATURES: lang.gnu.attr-section lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((section(".mydata"))) int sv = 42;
int main(void) {
  printf("%d\n", sv);
  return 0;
}
