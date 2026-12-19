// FEATURES: lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__(()) int e1 = 1;
__attribute__((__unused__)) int e2 = 2;
int main(void) {
  printf("%d %d\n", e1, e2);
  return 0;
}
