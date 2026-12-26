// FEATURES: lang.expr.cond-pointer-types
// ORACLE: any
/* ?: with pointers and null pointer constants */
#include <stdio.h>
int main(void) {
  int x = 1, y = 2;
  int *p = 1 ? &x : &y;
  printf("%d\n", *p);
  p = 0 ? &x : &y;
  printf("%d\n", *p);
  /* null pointer constant in one branch */
  int *q = 0 ? &x : 0;
  printf("%d\n", q == 0);
  /* void* with object pointer */
  void *v = 1 ? (void *)&x : &y;
  int *r = v;
  printf("%d\n", *r);
  /* qualified target type keeps qualifiers of the branch type */
  const int *cp = 0 ? (const int *)&x : &y;
  printf("%d\n", *cp);
  return 0;
}
