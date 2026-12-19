// FEATURES: lang.gnu.attribute
// MODE: run
#include <stdio.h>
int add(int a __attribute__((unused)), int b) { return a + b; }
int main(void) {
  printf("%d\n", add(40, 2));
  return 0;
}
