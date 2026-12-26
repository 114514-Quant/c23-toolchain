// FEATURES: libc.iso646.and_eq libc.iso646.or_eq libc.iso646.xor_eq libc.iso646.compl lang.expr.compound-assign
// MODE: run
#include <iso646.h>

int main(void) {
  unsigned x = 0xF0;
  x and_eq 0x3C; /* x &= 0x3C */
  if (x != 0x30) return 1;
  x or_eq 0x0F; /* x |= 0x0F */
  if (x != 0x3F) return 2;
  x xor_eq 0xFF; /* x ^= 0xFF */
  if (x != 0xC0) return 3;
  unsigned y = compl 0; /* ~0 */
  if (y != 0xFFFFFFFFu) return 4;
  unsigned char c = 0x55;
  c and_eq 0x0F;
  if (c != 0x05) return 5;
  c or_eq 0x20;
  if (c != 0x25) return 6;
  c xor_eq 0xFF;
  if (c != 0xDAu) return 7;
  /* Combined with the logical spellings. */
  unsigned z = 1;
  z and_eq 0; /* z &= 0 */
  if (z not_eq 0) return 8;
  if (not z ? 0 : 1) return 9; /* not z must be true now */
  return 0;
}
