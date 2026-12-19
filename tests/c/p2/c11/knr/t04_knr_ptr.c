// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Pointer parameters in the declaration list.
#include <stdio.h>
int sum3(p, n) const int *p; int n; {
  int s = 0;
  for (int i = 0; i < n; i++) s += p[i];
  return s;
}
int main(void) {
  int a[4] = {1, 2, 3, 4};
  printf("%d\n", sum3(a, 4));
  return 0;
}

