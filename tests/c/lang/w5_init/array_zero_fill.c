// FEATURES: lang.init.array lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
static int g[5] = {10, 20};
int main(void) {
  int a[5] = {1, 2, 3};
  for (int i = 0; i < 5; i++) printf("%d ", a[i]);
  printf("| ");
  for (int i = 0; i < 5; i++) printf("%d ", g[i]);
  printf("\n");
  return 0;
}
