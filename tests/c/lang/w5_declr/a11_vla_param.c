// FEATURES: lang.decl.vla lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int sum_row(int c, const int row[c]) {
  int s = 0;
  for (int j = 0; j < c; j++) s += row[j];
  return s;
}
static int total(int r, int c, int m[r][c]) {
  int s = 0;
  for (int i = 0; i < r; i++) s += sum_row(c, m[i]);
  return s;
}
int main(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  printf("%d\n", total(2, 3, m));
  return 0;
}
