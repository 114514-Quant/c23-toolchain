// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static void check(int a[10]) {
  printf("%d\n", (int)(sizeof a == sizeof(int *)));
}
int main(void) {
  int a[10];
  check(a);
  return 0;
}
