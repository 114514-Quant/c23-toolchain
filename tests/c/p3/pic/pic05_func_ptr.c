// FEATURES: lang.decl.func-ptr lang.func.func-pointer-call
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic05_ops.c
#include <stdio.h>
extern int add(int, int);
extern int mul(int, int);
int main(void) {
  int (*ops[2])(int, int) = { add, mul };
  int acc = 0;
  for (int i = 0; i < 2; i++) acc += ops[i](3, 4);
  int (*f)(int, int) = &add;
  printf("%d %d\n", acc, f(10, 5));
  return 0;
}
