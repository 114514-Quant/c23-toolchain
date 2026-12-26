// FEATURES: lang.decl.union lang.type.unsigned-wrap lang.type.int-conv
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

union Bytes { unsigned int u; unsigned char b[4]; };

int main(void) {
  union Bytes x;
  x.u = 0x11223344u;
  /* little-endian x86-64: least significant byte first */
  printf("%u %u %u %u\n", x.b[0], x.b[1], x.b[2], x.b[3]);
  x.b[0] = 0xFF;
  printf("%u\n", x.u);
  printf("%d\n", (int)sizeof(union Bytes));
  return 0;
}
