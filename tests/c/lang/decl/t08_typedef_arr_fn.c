// FEATURES: lang.decl.typedef lang.decl.array-declarator lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
typedef int arr5[5];
typedef int (*binop)(int, int);
static int add(int a, int b) { return a + b; }
int main(void) {
  arr5 a = {1, 2, 3, 4, 5};
  int s = 0;
  for (int i = 0; i < 5; i++)
    s += a[i];
  binop op = add;
  printf("%d %d\n", s, op(20, 22));
  return 0;
}
