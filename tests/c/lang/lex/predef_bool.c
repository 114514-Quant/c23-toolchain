// FEATURES: lang.lex.predef-constants
// ORACLE: any
#include <stdio.h>
int main(void) {
  bool a = 1;
  _Bool b = 0;
  printf("%d %d\n", (int)a, (int)b);
  printf("%d %d\n", (int)sizeof(bool), (int)sizeof(_Bool));
  a = false;
  printf("%d %d\n", (int)a, (int)!!5);
  return 0;
}
