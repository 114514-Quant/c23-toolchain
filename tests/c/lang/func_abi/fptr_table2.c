// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr lang.stmt.for
// ORACLE: any
#include <stdio.h>
static int twice(int x) { return 2 * x; }
static int inc(int x) { return x + 1; }
static int add(int a, int b) { return a + b; }
static int max2(int a, int b) { return a > b ? a : b; }
static int apply(int (*f)(int), int x) { return f(x); }
static int fold(int (*f)(int, int), const int *v, int n) {
  int acc = v[0];
  for (int i = 1; i < n; i++) acc = f(acc, v[i]);
  return acc;
}
int main(void) {
  printf("%d %d\n", apply(twice, 21), apply(inc, 41));
  int v[5] = {3, 1, 4, 1, 5};
  printf("%d %d\n", fold(add, v, 5), fold(max2, v, 5));
  return 0;
}
