// FEATURES: lang.init.static-address lang.decl.func-ptr
// Function designators as address constants
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int (*fp1)(int, int) = add;
static int (*fp2)(int, int) = &add;
int main(void) {
  static int (*fp3)(int, int) = add;
  printf("%d %d %d %d\n", fp1(2, 3), fp2(4, 5), fp3(6, 7), fp1 == fp2);
  return 0;
}
