// FEATURES: lang.decl.union lang.expr.sizeof lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>

union Value { unsigned int u; unsigned char b[4]; };

int main(void) {
  _Static_assert(sizeof(union Value) == 4, "size");
  union Value v;
  v.u = 0x11223344u;
  /* little-endian x86-64: least significant byte first */
  printf("%u %u %u %u\n", v.b[0], v.b[1], v.b[2], v.b[3]);
  v.b[0] = 0xFF;
  printf("%u\n", v.u);
  return 0;
}
