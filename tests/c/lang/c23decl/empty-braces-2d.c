// FEATURES: lang.init.empty-braces
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[2][3] = {};
  int b[2][2] = { {}, {} };
  int sum = 0;
  for (int i = 0; i < 2; i++) for (int j = 0; j < 3; j++) sum += a[i][j] + b[i][j % 2];
  printf("%d %d\n", sum, a[1][2]);
  return 0;
}
