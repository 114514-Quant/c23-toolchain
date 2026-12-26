// FEATURES: lang.lex.float-dec
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(1.5f));
  printf("%d\n", (int)sizeof(1.5));
  printf("%d\n", (int)sizeof(1.5l));
  printf("%d\n", (int)(1.5 * 2));
  printf("%d\n", (int)1e3);
  printf("%d\n", (int)(.5 * 4));
  printf("%d\n", (int)(5. * 2));
  printf("%d\n", (int)(1.5e-2 * 1000));
  printf("%d\n", (int)2.5);
  printf("%d\n", (int)-2.5);
  return 0;
}
