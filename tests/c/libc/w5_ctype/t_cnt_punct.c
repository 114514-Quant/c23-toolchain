// FEATURES: libc.ctype.ispunct
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.9: ispunct in the "C" locale is true for the printing characters
 * other than space and the alphanumeric characters: 94 - 62 = 32 characters. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (ispunct(c)) n++;
  if (n != 32) return 1;
  if (ispunct(EOF)) return 2;
  if (!ispunct('!') || !ispunct('@') || !ispunct('[') || !ispunct('~'))
    return 3;
  if (ispunct(' ') || ispunct('0') || ispunct('9') || ispunct('A') ||
      ispunct('Z') || ispunct('a') || ispunct('z') || ispunct(0) ||
      ispunct(0x7F) || ispunct(0x80) || ispunct(0xFF))
    return 4;
  return 0;
}
