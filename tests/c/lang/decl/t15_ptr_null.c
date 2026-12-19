// FEATURES: lang.decl.pointer-declarator lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int id(int x) { return x; }
int main(void) {
  int *p = 0;
  int (*fp)(int) = 0;
  printf("%d %d\n", p == 0, fp == 0);
  fp = id;
  printf("%d\n", fp != 0);
  return 0;
}
