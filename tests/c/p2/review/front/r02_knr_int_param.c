// FEATURES: lang.std.knr-def lang.type.promotion
// Control pin: K&R definition with an `int` parameter works correctly
// (the promotion is the identity), so the r01 defect is specific to the
// float->double promotion path.
// CFLAGS: -std=gnu11
// MODE: run
#include <stdio.h>
int f(x) int x; { return x + 1; }
int main(void) {
  printf("%d\n", f(41));
  return 0;
}
