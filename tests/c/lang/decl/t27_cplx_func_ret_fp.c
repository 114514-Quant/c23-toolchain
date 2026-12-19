/* pick: a function returning a pointer to a function. */
// FEATURES: lang.decl.complex-declarator lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
static int (*pick(int which))(int, int) {
  return which ? add : sub;
}
int main(void) {
  int (*fp)(int, int) = pick(1);
  printf("%d\n", fp(10, 3));
  fp = pick(0);
  printf("%d\n", fp(10, 3));
  return 0;
}
