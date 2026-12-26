// FEATURES: libc.ctype.isgraph
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.6: isgraph in the "C" locale is true for the printing characters
 * other than space: 0x21-0x7E, 94 characters. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isgraph(c)) n++;
  if (n != 94) return 1;
  if (isgraph(EOF)) return 2;
  if (!isgraph('!') || !isgraph('0') || !isgraph('A') || !isgraph('Z') ||
      !isgraph('a') || !isgraph('~'))
    return 3;
  if (isgraph(' ') || isgraph(0) || isgraph(0x1F) || isgraph(0x7F) ||
      isgraph(0x80) || isgraph(0xFF))
    return 4;
  return 0;
}
