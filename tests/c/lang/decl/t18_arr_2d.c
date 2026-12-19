// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int s = 0;
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++)
      s += m[i][j];
  printf("%d %d %d\n", m[1][2], m[0][0], s);
  return 0;
}
