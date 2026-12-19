// FEATURES: lang.init.designated
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[4] = {[1] = 1, [1] = 2, [3] = 3};
  for (int i = 0; i < 4; i++) printf("%d ", a[i]);
  printf("\n");
  return 0;
}
