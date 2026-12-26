// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int N = 6;
int a[N] = {1, 2, 3, 4, 5, 6};
int b[N * 2];
int main(void) {
  printf("%zu %zu %d\n", sizeof a / sizeof a[0], sizeof b / sizeof b[0], a[N - 1]);
  return 0;
}
