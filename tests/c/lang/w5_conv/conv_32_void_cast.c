// FEATURES: lang.type.void-ptr
// MODE: run
// ORACLE: any
// 6.3.2.2: (void) casts discard values; void expressions may stand alone
#include <stdio.h>
static int f(void) { return 7; }
int main(void) {
  (void)f();
  int y = (f(), 8);
  printf("%d\n", y);
  (void)0;
  double d = 2.5;
  (void)d;
  printf("%d\n", y);
  return 0;
}
