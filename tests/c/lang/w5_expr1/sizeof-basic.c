// FEATURES: lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
struct S { int a; int b; };
int main(void) {
  int a[10];
  printf("%d %d %d %d\n",
         (int)sizeof(int), (int)sizeof(struct S), (int)sizeof a, (int)sizeof a[0]);
  printf("%d %d\n", (int)_Alignof(int), (int)_Alignof(struct S));
  return 0;
}
