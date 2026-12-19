// FEATURES: lang.lex.predef-constants
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", true, false, (int)true);
  printf("%d %d\n", true + true, true && false);
  printf("%d %d\n", !true, !false);
  printf("%d %d\n", (int)sizeof(true), (int)sizeof(false));
  bool b = true;
  printf("%d\n", b == 1);
  return 0;
}
