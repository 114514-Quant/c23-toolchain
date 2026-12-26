// FEATURES: lang.expr.sizeof
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%zu %zu %zu\n", sizeof(char), sizeof(int), sizeof(long));
  printf("%zu %zu\n", sizeof(double), sizeof(long double));
  int a[10];
  printf("%zu %zu\n", sizeof a, sizeof a / sizeof a[0]);
  printf("%zu\n", sizeof a[0]);
  char s[] = "hello";
  printf("%zu %zu\n", sizeof s, sizeof s - 1);
  printf("%zu\n", sizeof(s + 0));
  printf("%zu\n", sizeof('a'));
  printf("%zu\n", sizeof(1 + 1L));
  return 0;
}
