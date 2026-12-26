// FEATURES: lang.decl.func-ptr
// MODE: run
// ORACLE: any
// 6.3.2.1p4: a function designator converts to a pointer to the function
#include <stdio.h>
static int add(int a, int b) { return a + b; }
int main(void) {
  int (*fp)(int, int) = add;
  printf("%d\n", add(2, 3));
  printf("%d\n", (*fp)(2, 3));
  printf("%d\n", fp(2, 3));
  printf("%d\n", (*&add)(2, 3));
  printf("%d\n", fp == &add);
  printf("%d\n", fp == add);
  return 0;
}
