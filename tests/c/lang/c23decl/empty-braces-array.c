// FEATURES: lang.init.empty-braces
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[4] = {};
  int b[3] = {0};
  int c[2][2] = {};
  int sum = 0;
  for (int i = 0; i < 4; i++) sum += a[i];
  for (int i = 0; i < 3; i++) sum += b[i];
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) sum += c[i][j];
  printf("%d\n", sum);
  return 0;
}
