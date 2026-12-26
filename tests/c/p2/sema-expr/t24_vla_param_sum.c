// FEATURES: lang.decl.vla
// 1D VLA function parameters: `int a[n]` adjusts to `int *`, subscript works
#include <stdio.h>
static long sumv(int n, int a[n]) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s;
}
static int pick(int n, int a[n], int i) {
  return a[i];
}
int main(void) {
  int n = 4;
  int v[n];
  for (int i = 0; i < n; i++)
    v[i] = i * i;
  printf("%ld %d\n", sumv(n, v), pick(n, v, 3));
  printf("%zu\n", sizeof v);
  return 0;
}
