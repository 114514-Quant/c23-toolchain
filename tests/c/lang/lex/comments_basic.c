// FEATURES: lang.lex.comments
// ORACLE: any
#include <stdio.h>
int main(void) {
  int/**/x = 1;          /* comment = one space */
  int y = x/**/+ 2;      /* 1 + 2 */
  // line comment
  int z = 4; // another
  printf("%d %d %d\n", x, y, z);
  printf("%d\n", 1/**/+/**/2);
  return 0;
}
