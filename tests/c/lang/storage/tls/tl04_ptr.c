// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
_Thread_local int t = 1;
int *addr(void) { return &t; }
int main(void) {
  int *p1 = addr();
  *p1 = 8;
  int *p2 = addr();
  printf("%d\n", *p2);
  printf("%d\n", p1 == p2);
  return 0;
}
