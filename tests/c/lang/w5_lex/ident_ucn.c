// FEATURES: lang.lex.identifiers
// ORACLE: any
// C23 6.4.2/6.4.3: identifiers may contain universal character names
// designating characters outside the basic source character set.
#include <stdio.h>
int caf\u00e9 = 5;
int \u4e2d\u6587 = 3;
int _\u00e9 = 1;
int \u00e9x = 4;
int main(void) {
  printf("%d %d %d %d\n", caf\u00e9, \u4e2d\u6587, \u00e9x, _\u00e9);
  return 0;
}
