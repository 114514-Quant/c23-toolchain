// FEATURES: libc.ctype.isblank libc.ctype.isspace
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.3: the blank set in the "C" locale is exactly { ' ', '\t' };
 * both are also whitespace (7.4.1.10), and the other whitespace characters
 * are not blank. */
int main(void) {
  if (!isblank(' ') || !isblank('\t')) return 1;
  if (isblank('\n') || isblank('\v') || isblank('\f') || isblank('\r'))
    return 2;
  if (!isspace(' ') || !isspace('\t')) return 3;
  if (isblank(0) || isblank(0x1F) || isblank(0x7F) || isblank(0x80) ||
      isblank(0xFF) || isblank(EOF))
    return 4;
  return 0;
}
