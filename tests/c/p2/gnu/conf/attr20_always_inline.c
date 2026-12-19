// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>

__attribute__((always_inline)) inline int sq(int x) { return x * x; }
__attribute__((noinline)) int cube(int x) { return x * x * x; }

int main(void) {
  printf("%d\n", sq(7));
  printf("%d\n", cube(3));
  return 0;
}
