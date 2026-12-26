// FEATURES: lang.lex.predef-constants
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  bool b = true;
  int x = (int)true + (int)false;
  printf("%d %d %d\n", x, (int)b, false == 0);
  return 0;
}
