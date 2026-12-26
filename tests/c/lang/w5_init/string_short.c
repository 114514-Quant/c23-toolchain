// FEATURES: lang.init.string-array lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
static char g[6] = "ab";
int main(void) {
  char s[6] = "cd";
  printf("%d %d %d %d\n", g[0], g[1], s[2], s[5]);
  return 0;
}
