// FEATURES: libc.ctype.isalpha
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.2: isalpha in the "C" locale is true only for the 52 basic
 * letters A-Z and a-z. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isalpha(c)) n++;
  if (n != 52) return 1;
  if (isalpha(EOF)) return 2;
  if (!isalpha('A') || !isalpha('Z') || !isalpha('a') || !isalpha('z'))
    return 3;
  if (isalpha('@') || isalpha('[') || isalpha('`') || isalpha('{') ||
      isalpha('0') || isalpha('9') || isalpha(' ') || isalpha('\n') ||
      isalpha(0) || isalpha(0x7F) || isalpha(0x80) || isalpha(0xFF))
    return 4;
  return 0;
}
