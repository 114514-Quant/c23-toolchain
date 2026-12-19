// FEATURES: lang.init.string-array
// ORACLE: any
#include <stdio.h>
int main(void) {
  char s[4] = "abc";
  printf("%d %d %d %d\n", (int)sizeof s, s[0], s[2], s[3]);
  return 0;
}
