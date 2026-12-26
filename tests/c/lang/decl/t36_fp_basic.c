// FEATURES: lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int twice(int x) { return 2 * x; }
int main(void) {
  int (*fp)(int) = twice;
  printf("%d\n", fp(21));
  printf("%d\n", (*fp)(21));
  fp = &twice;
  printf("%d\n", fp(5));
  return 0;
}
