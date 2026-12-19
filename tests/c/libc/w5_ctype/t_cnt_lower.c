// FEATURES: libc.ctype.islower
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.7: islower in the "C" locale is true only for the 26 lowercase
 * letters a-z. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (islower(c)) n++;
  if (n != 26) return 1;
  if (islower(EOF)) return 2;
  if (!islower('a') || !islower('m') || !islower('z')) return 3;
  if (islower('A') || islower('Z') || islower('@') || islower('[') ||
      islower('{') || islower('0') || islower(' ') || islower(0x7F) ||
      islower(0x80) || islower(0xFF))
    return 4;
  return 0;
}
