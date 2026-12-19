// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Two old-style definitions, one calling the other.
#include <stdio.h>
int inner();
int outer();
int main(void) {
  printf("%d\n", outer(5));
  return 0;
}
int inner(x) int x; { return x * x; }
int outer(x) int x; { return inner(x) + 1; }

