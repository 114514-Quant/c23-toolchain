// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr lang.decl.struct
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
typedef struct { int (*op)(int, int); const char *name; } BinOp;
int main(void) {
  BinOp ops[2] = {{add, "add"}, {mul, "mul"}};
  for (int i = 0; i < 2; i++) printf("%s(3,4)=%d\n", ops[i].name, ops[i].op(3, 4));
  return 0;
}
