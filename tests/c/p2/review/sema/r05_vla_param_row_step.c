// FEATURES: lang.decl.vla lang.expr.pointer-arith lang.expr.sizeof-vla
// MODE: run
// A VLA parameter `int a[n][m]` decays to a pointer to `int[m]`: pointer arithmetic
// steps by the row size and sizeof(*a) is the row size (C11 6.7.6.3p7).
#include <stdio.h>
int f(int n, int m, int a[n][m]) {
  int d = (int)((char *)(a + 1) - (char *)a);
  return d == m * (int)sizeof(int) && (int)sizeof(*a) == m * (int)sizeof(int);
}
int main(void) {
  int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
  printf("%d\n", f(2, 3, a));
  return 0;
}
