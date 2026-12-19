// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// An array parameter in the declaration list decays to a pointer.
#include <stdio.h>
int sum(a, n) int a[]; int n; { int s = 0; for (int i = 0; i < n; i++) s += a[i]; return s; }
int main(void) {
  int v[4] = {1, 2, 3, 4};
  printf("%d\n", sum(v, 4));
  return 0;
}
