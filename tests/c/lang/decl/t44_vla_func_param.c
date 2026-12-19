// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
static int sum(int n, int a[n]) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s;
}
static int fill(int n, int m, int a[n][m]) {
  int s = 0;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      a[i][j] = i + j;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      s += a[i][j];
  return s;
}
int main(void) {
  int a[3] = {5, 6, 7};
  printf("%d\n", sum(3, a));
  int m[2][3];
  printf("%d\n", fill(2, 3, m));
  return 0;
}
