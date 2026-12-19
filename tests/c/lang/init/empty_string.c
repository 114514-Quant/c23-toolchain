// ORACLE: any
// FEATURES: lang.init.string-array
#include <stdio.h>
int main(void) {
  char e[] = "";
  char f[4] = "";
  printf("%d %d %d\n", (int)sizeof e, e[0], f[3]);
  return 0;
}
