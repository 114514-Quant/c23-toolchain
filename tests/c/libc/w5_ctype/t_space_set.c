// FEATURES: libc.ctype.isspace
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.10: the whitespace set in the "C" locale is exactly
 * { ' ', '\t', '\n', '\v', '\f', '\r' }. */
int main(void) {
  if (!isspace(' ') || !isspace('\t') || !isspace('\n') || !isspace('\v') ||
      !isspace('\f') || !isspace('\r'))
    return 1;
  if (isspace(0x08) || isspace(0x0E) || isspace(0x1F) || isspace(0x7F) ||
      isspace(0x80) || isspace(0xA0) || isspace(EOF))
    return 2;
  return 0;
}
