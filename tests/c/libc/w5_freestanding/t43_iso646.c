// FEATURES: libc.iso646.and libc.iso646.or libc.iso646.not libc.iso646.xor
// MODE: run
// C23 <iso646.h>
// C23 <iso646.h>: the eleven textual macros.
#include <iso646.h>

int main(void) {
  int a = 0xF0, b = 0x0F;
  if ((a bitand b) != 0) return 1;
  if ((a bitor b) != 0xFF) return 2;
  if ((a xor b) != 0xFF) return 3;
  if ((compl 0u) != 0xFFFFFFFFu) return 4;
  if (not 0 != 1) return 5;
  if (not 1 != 0) return 6;
  int t = 1, f = 0;
  if (not (t and f) != 1) return 7;
  if (not (t or f) != 0) return 8;
  if (t and not f) { } else return 9;
  if (1 == 1 and 2 not_eq 3) { } else return 10;
  /* Compound-assignment spellings. */
  int x = 0xF0;
  x and_eq 0x3C; if (x != 0x30) return 11;
  x or_eq  0x03; if (x != 0x33) return 12;
  x xor_eq 0xFF; if (x != 0xCC) return 13;
  return 0;
}
