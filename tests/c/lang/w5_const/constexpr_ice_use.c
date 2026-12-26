// FEATURES: lang.decl.constexpr lang.expr.const-expr
// constexpr objects in integer-constant-expression contexts (C23 6.7.1)
#include <stdio.h>
constexpr int k = 4;
constexpr int n = k * 2;
int arr[n];
enum E { E1 = k + 1 };
struct S { int f : k * 2; };
int main(void) {
  int r = 0;
  switch (1) { case n: r = 100; break; default: r = 0; }
  _Static_assert(n == 8, "n");
  printf("%d %d %d %d\n", r, (int)(sizeof arr / sizeof *arr), E1, (int)sizeof(struct S));
  return 0;
}
