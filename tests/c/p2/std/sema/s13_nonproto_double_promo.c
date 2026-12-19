// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A float argument at an unprototyped call is promoted to double
// (C11 6.5.2.2p6).
#include <stdio.h>
double twice();
double twice(d) double d; { return 2 * d; }
int main(void) {
  float f = 1.5f;
  double r = twice(f);
  int n = (int)(r * 10);
  printf("%d\n", n);
  return 0;
}
