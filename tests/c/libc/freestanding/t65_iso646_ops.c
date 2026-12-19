// FEATURES: libc.iso646.and libc.iso646.or libc.iso646.not libc.iso646.xor libc.iso646.bitand libc.iso646.bitor libc.iso646.compl libc.iso646.not_eq
// MODE: run
#include <iso646.h>

int main(void) {
  /* Logical spellings. */
  if (!(1 and 1)) return 1;
  if (1 and 0) return 2;
  if (!(0 or 1)) return 3;
  if (0 or 0) return 4;
  if (not 1) return 5;
  if (!(not 0)) return 6;
  if (1 not_eq 2 ? 0 : 1) return 7;
  if (!(1 == 1)) return 8;
  /* Bitwise spellings. */
  if ((0xF0 bitand 0x0F) != 0x00) return 9;
  if ((0xF0 bitor 0x0F) != 0xFF) return 10;
  if ((0xFF xor 0x0F) != 0xF0) return 11;
  if ((compl 0xFF) != ~0xFF) return 12;
  if ((compl 0) != -1) return 13;
  /* Precedence is that of the operators they name. */
  int a = 5, b = 3;
  if (!(a > b and b > 0 or 0)) return 14;
  if ((1 bitand 3) != 1) return 15;
  return 0;
}
