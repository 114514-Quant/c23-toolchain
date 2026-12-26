// FEATURES: lang.gnu.attr-section lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((section(".mytext"))) int f(void) { return 3; }
int main(void) {
  printf("%d\n", f());
  return 0;
}
