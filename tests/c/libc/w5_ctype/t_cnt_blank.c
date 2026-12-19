// FEATURES: libc.ctype.isblank
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.3: isblank in the "C" locale is true only for space and
 * horizontal tab. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isblank(c)) n++;
  if (n != 2) return 1;
  if (isblank(EOF)) return 2;
  if (!isblank(' ') || !isblank('\t')) return 3;
  if (isblank('\n') || isblank('\v') || isblank('\f') || isblank('\r') ||
      isblank('0') || isblank('a') || isblank(0) || isblank(0x7F) ||
      isblank(0x80) || isblank(0xFF))
    return 4;
  return 0;
}
