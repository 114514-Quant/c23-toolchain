// FEATURES: lang.type.promotion
// MODE: run
// ORACLE: any
// 6.3.1.1p2: a bit-field promotes to int when int can represent all its values
#include <stdio.h>
struct S { unsigned int u31 : 31; unsigned int u32 : 32; };
int main(void) {
  struct S s = { 1u, 2u };
  printf("%d\n", (int)_Generic(s.u31 + 0, int: 1, unsigned int: 2, default: 0));
  printf("%d\n", (int)_Generic(s.u31 + 0u, unsigned int: 1, int: 2, default: 0));
  printf("%d\n", (int)_Generic(s.u32 + 0, int: 1, unsigned int: 2, default: 0));
  printf("%d\n", s.u31 + 0);
  return 0;
}
