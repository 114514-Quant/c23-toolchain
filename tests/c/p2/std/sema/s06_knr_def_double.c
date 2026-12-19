// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A double parameter in an old-style definition.
#include <stdio.h>
double avg(a, b) double a; double b; { return (a + b) / 2; }
int main(void) {
  double d = avg(3.0, 8.0);
  int r = (int)(d * 10);
  printf("%d\n", r);
  return 0;
}
