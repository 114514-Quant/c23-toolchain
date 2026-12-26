// FEATURES: libc.ctype.isspace
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.10: isspace in the "C" locale is true for the 5 whitespace
 * characters 0x09-0x0D plus the space character 0x20: 6 characters. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isspace(c)) n++;
  if (n != 6) return 1;
  if (isspace(EOF)) return 2;
  if (!isspace(' ') || !isspace('\t') || !isspace('\n') || !isspace('\v') ||
      !isspace('\f') || !isspace('\r'))
    return 3;
  if (isspace(0) || isspace(0x08) || isspace(0x0E) || isspace(0x1F) ||
      isspace('a') || isspace(0x7F) || isspace(0x80) || isspace(0xFF))
    return 4;
  return 0;
}
