// FEATURES: lang.lex.identifiers
// ORACLE: any
#include <stdio.h>
int main(void) {
  int caf\u00e9 = 5;          /* é as UCN */
  int \u4e2d\u6587 = 3;      /* CJK identifier */
  int _\u00e9 = 1;
  printf("%d %d %d\n", caf\u00e9, \u4e2d\u6587, _\u00e9);
  return 0;
}
