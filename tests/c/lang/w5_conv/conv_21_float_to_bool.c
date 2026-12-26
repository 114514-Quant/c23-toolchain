// FEATURES: lang.type.float-conv lang.type.bool
// MODE: run
// ORACLE: any
// 6.3.1.7: real floating to _Bool: zero is false, NaN and everything else true
#include <stdio.h>
int main(void) {
  printf("%d\n", (_Bool)0.0);
  printf("%d\n", (_Bool)0.5);
  printf("%d\n", 1e-30 ? 1 : 0);
  printf("%d\n", !0.0);
  printf("%d\n", !0.5);
  printf("%d\n", 0.0 ? 10 : 20);
  return 0;
}
