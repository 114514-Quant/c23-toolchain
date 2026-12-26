// FEATURES: lang.init.array lang.stmt.for
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int grid[3][4];
int main(void) {
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++) grid[i][j] = i * 10 + j;
  int s = 0;
  for (int i = 0; i < 10; i++) s += i;
  int t = 0;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++) t += grid[i][j];
  printf("%d %d %d\n", s, t, grid[2][3]);
  return 0;
}
