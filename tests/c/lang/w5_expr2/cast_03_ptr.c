// FEATURES: lang.expr.cast lang.type.pointer-conv lang.type.void-ptr
// ORACLE: any
#include <stdio.h>
#include <stdint.h>
int main(void) {
  int x = 42;
  void *vp = &x;
  int *ip = (int *)vp;
  printf("%d\n", *ip);
  printf("%d\n", ip == &x);
  /* round trip through an integer type */
  uintptr_t u = (uintptr_t)vp;
  void *back = (void *)u;
  printf("%d\n", back == vp);
  /* char* view of the same object */
  char *cp = (char *)&x;
  printf("%d\n", (void *)cp == vp);
  /* null pointer casts */
  int *np = (int *)0;
  void *nvp = (void *)np;
  printf("%d\n", nvp == (void *)0);
  printf("%d\n", (int *)0 == (char *)0);
  /* cast away qualifiers, read only */
  const int ci = 7;
  int *q = (int *)&ci;
  printf("%d\n", *q);
  return 0;
}
