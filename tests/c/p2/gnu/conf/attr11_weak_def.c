// FEATURES: lang.gnu.attr-weak lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((weak)) int wv = 5;
__attribute__((weak)) int wf(int x) { return x * 2; }

int main(void) {
  printf("%d\n", wv);
  printf("%d\n", wf(21));
  return 0;
}
