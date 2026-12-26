// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A non-prototype declaration may still specify the return type.
#include <stdio.h>
double half();
int main(void) {
  double d = half(5.0);
  printf("%d\n", (int)(d * 10.0));
  return 0;
}
double half(double v) { return v / 2.0; }

