// FEATURES: lang.type.float-conv lang.type.bool
// MODE: run
// real floating -> _Bool: zero is false, everything else (incl. NaN) is true
#include <stdio.h>

int main(void) {
  _Bool b0 = 0.0;
  _Bool b1 = 0.5;
  _Bool b2 = -0.0;
  _Bool b3 = 2.5;
  _Bool b4 = -1.0f;
  printf("%d %d %d %d %d\n", b0, b1, b2, b3, b4);
  printf("%d\n", 1.5 ? 10 : 20);
  printf("%d\n", 0.0 ? 10 : 20);
  printf("%d\n", -0.0 ? 10 : 20);
  printf("%d\n", !1.5);
  printf("%d\n", !0.0);
  double x = 3.25;
  printf("%d\n", x ? 1 : 0);
  printf("%d\n", (x - 3.25) ? 1 : 0);
  return 0;
}
