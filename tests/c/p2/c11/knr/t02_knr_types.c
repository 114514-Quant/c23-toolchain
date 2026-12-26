// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A K&R definition with parameters of several types.
#include <stdio.h>
long combine(a, b, c) int a; long b; int c; { return a * 1000000L + b * 100 + c; }
int main(void) {
  printf("%ld\n", combine(1, 23, 4));
  return 0;
}

