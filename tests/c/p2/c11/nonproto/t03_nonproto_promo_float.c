// FEATURES: lang.std.nonproto-decl lang.func.float-args lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// float arguments are promoted to double when calling without a prototype.
#include <stdio.h>
int twice();
int main(void) {
  float v = 2.5f;
  printf("%d\n", twice(v));
  return 0;
}
int twice(double x) { return (int)(x * 2.0); }

