// FEATURES: lang.decl.union lang.expr.member
// ORACLE: any
#include <stdio.h>

union Reg { unsigned int u32; unsigned short u16[2]; unsigned char u8[4]; };

int main(void) {
  union Reg r;
  r.u32 = 0;
  r.u16[0] = 0xBEEF;
  r.u16[1] = 0x1234;
  printf("%u\n", r.u32);   /* 0x1234BEEF */
  r.u8[0] = 1;
  printf("%u %u\n", r.u16[0], (unsigned)r.u8[1]);
  return 0;
}
