// FEATURES: lang.std.knr-def lang.diag.return-type
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A K&R definition may omit the return type (implicit int, as GCC 13 accepts with a
// warning); the program must still run correctly.
#include <stdio.h>
int twice(x) int x; { return x + x; }
int main(void) {
  printf("%d\n", twice(21));
  return 0;
}
