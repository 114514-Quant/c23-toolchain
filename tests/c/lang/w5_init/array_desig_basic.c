// FEATURES: lang.init.designated
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[6] = {1, [3] = 4, 2};
  for (int i = 0; i < 6; i++) printf("%d ", a[i]);
  printf("\n");
  return 0;
}
