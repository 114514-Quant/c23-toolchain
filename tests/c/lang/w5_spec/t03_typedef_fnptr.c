// FEATURES: lang.decl.typedef lang.decl.func-ptr
// MODE: run
// ORACLE: any
// C23 6.7.8: a typedef may name a function pointer type
#include <stdio.h>
typedef int (*binop)(int, int);
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
int main(void) {
  binop f = add;
  printf("%d\n", f(3, 4));
  f = mul;
  printf("%d\n", f(3, 4));
  printf("%zu\n", sizeof(binop));
  return 0;
}
