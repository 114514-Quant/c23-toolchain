// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>

__attribute__((const)) int square(int x) { return x * x; }
__attribute__((pure)) int twice(int x) { return 2 * x; }

int main(void) {
  int r = 0;
  for (int i = 0; i < 5; i++)
    r += square(i);
  printf("%d\n", r);
  printf("%d\n", twice(21));
  return 0;
}
