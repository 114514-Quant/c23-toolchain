// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[10];
  int m[2][3];
  printf("%zu %zu %zu\n", sizeof a, sizeof a / sizeof a[0], sizeof m);
  return 0;
}
