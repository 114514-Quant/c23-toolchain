#include <stdio.h>
// FEATURES: lang.opt.inline lang.decl.func-ptr lang.init.static-address lang.expr.addr-deref
// ORACLE: any
static int add1(int x) { return x + 1; }
static int sub1(int x) { return x - 1; }
int main(void) {
  int (*fp)(int) = add1;
  int r = fp(10) + add1(20) + (fp == sub1 ? 0 : 1);
  printf("%d\n", r);
  fp = sub1;
  printf("%d\n", fp(30));
  return 0;
}
