// FEATURES: lang.lex.float-dec
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", (int)0.5, (int).5, (int)5.);
  printf("%d %d %d\n", (int)1e3, (int)1E3, (int)1e+3);
  printf("%d %d\n", 1e-3 == 0.001, 1e3 == 1000.0);
  printf("%d %d\n", (int)2.5e1, (int)0.0);
  return 0;
}
