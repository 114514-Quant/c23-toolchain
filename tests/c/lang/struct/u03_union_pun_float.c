// FEATURES: lang.decl.union lang.type.float-conv
// ORACLE: any
#include <stdio.h>

union FP { float f; unsigned int u; };

int main(void) {
  union FP x;
  x.f = 1.0f;
  /* IEEE-754 binary32 1.0 == 0x3F800000 */
  printf("%u\n", x.u);
  x.u = 0x40000000u;
  printf("%d\n", x.f == 2.0f);
  return 0;
}
