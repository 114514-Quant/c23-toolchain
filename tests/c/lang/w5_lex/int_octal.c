// FEATURES: lang.lex.int-oct lang.lex.int-hex
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", 0755);
  printf("%d\n", 0777);
  printf("%d\n", 0);
  printf("%d\n", 0x0);
  printf("%d\n", 0XABC);
  return 0;
}
