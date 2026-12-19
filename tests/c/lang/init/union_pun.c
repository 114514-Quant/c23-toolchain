// FEATURES: lang.type.unsigned-wrap lang.init.union
#include <stdio.h>
union Bits { unsigned u; unsigned char b[4]; };
int main(void) {
  union Bits x = {.b = {0x11, 0x22, 0x33, 0x44}};
  union Bits y = {.u = 0x01020304u};
  printf("%x\n", x.u);
  printf("%x %x %x %x\n", y.b[0], y.b[1], y.b[2], y.b[3]);
  return 0;
}
