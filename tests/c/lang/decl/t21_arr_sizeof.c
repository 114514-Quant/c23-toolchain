// FEATURES: lang.decl.array-declarator lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[10];
  int m[3][4];
  printf("%zu %zu %zu %zu\n", sizeof a, sizeof a[0], sizeof m, sizeof m[0]);
  printf("%zu\n", sizeof a / sizeof a[0]);
  return 0;
}
