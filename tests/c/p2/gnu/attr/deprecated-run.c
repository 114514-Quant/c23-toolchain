// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((deprecated)) int old_fn(void) { return 21; }
int main(void) {
  printf("%d\n", old_fn());
  return 0;
}
