// FEATURES: lang.init.string-array lang.init.array

#include <stdio.h>
int main(void) {
  char names[3][6] = {"ab", "cdef", ""};
  char grid[2][4] = {"xy", "z"};
  printf("%s %s %s\n", names[0], names[1], names[2]);
  printf("%d%d%d%d%d%d\n", names[0][0], names[0][1], names[0][2], names[0][3], names[0][4], names[0][5]);
  printf("%s %d\n", grid[1], grid[0][2]);
  return 0;
}
