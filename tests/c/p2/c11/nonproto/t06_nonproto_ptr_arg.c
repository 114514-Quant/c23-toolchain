// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Pointer arguments are not subject to the default argument promotions.
#include <stdio.h>
int first();
int main(void) {
  int a = 77;
  printf("%d\n", first(&a));
  return 0;
}
int first(const int *p) { return *p; }

