// FEATURES: lang.decl.storage-static lang.expr.addr-deref
// The address of a file-scope object is stable and the object persists.
#include <stdio.h>
int counter = 0;
int *addr(void) { return &counter; }
int main(void) {
  int *p1 = addr();
  int *p2 = addr();
  *p1 = 5;
  printf("%d %d\n", *p2, counter);
  printf("%d\n", p1 == p2);
  *p2 = 9;
  printf("%d\n", counter);
  return 0;
}
