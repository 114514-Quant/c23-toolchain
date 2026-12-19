// FEATURES: lang.lex.int-oct
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", 0, 01, 010, 0777);
  printf("%d %d\n", 07777777777, 00);
  return 0;
}
