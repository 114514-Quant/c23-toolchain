// FEATURES: lang.expr.sizeof-vla lang.decl.vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 5;
  int a[n];
  printf("%zu\n", sizeof a / sizeof a[0]);
  n = 9;
  int b[n];
  printf("%zu\n", sizeof b / sizeof b[0]);
  return 0;
}
