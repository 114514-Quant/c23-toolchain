// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
enum { N = 3 };
int main(void) {
  int a[N * 2 + 1];
  for (int i = 0; i < 7; i++) a[i] = i + 1;
  int s = 0;
  for (int i = 0; i < 7; i++) s += a[i];
  printf("%zu %d\n", sizeof a / sizeof a[0], s);
  return 0;
}
