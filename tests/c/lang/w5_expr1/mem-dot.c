// FEATURES: lang.expr.member
// ORACLE: any
#include <stdio.h>
struct S { int a; char b; };
int main(void) {
  struct S s = {1, 'x'};
  s.a = 10;
  printf("%d %c %d\n", s.a, s.b, (int)sizeof(struct S));
  return 0;
}
