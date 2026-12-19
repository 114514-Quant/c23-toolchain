// FEATURES: lang.std.knr-def lang.decl.array-declarator lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// An array parameter in the declaration list is adjusted to a pointer.
#include <stdio.h>
int head();
int main(void) {
  int a[3] = {9, 8, 7};
  printf("%d\n", head(a));
  return 0;
}
int head(a) int a[]; { return a[0]; }

