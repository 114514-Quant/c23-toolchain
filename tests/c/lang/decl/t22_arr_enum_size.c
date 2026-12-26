// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
enum { N = 4 };
int main(void) {
  int a[8];
  for (int i = 0; i < N * 2; i++)
    a[i] = i;
  printf("%zu %d\n", sizeof a / sizeof a[0], a[7]);
  return 0;
}
