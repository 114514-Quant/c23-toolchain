// FEATURES: lang.lex.keywords
// ORACLE: any
// C23 6.4.1: bool, true and false are keywords in their own right (no
// <stdbool.h> needed); true/false have type bool.
#include <stdio.h>
int main(void) {
  bool b = true;
  if (false) b = false;
  printf("%d %d %d %d\n", (int)b, (int)sizeof(true), true == 1, false == 0);
  printf("%d %d\n", true + true, (int)sizeof(bool));
  return 0;
}
