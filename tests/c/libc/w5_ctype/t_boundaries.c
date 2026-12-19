// FEATURES: libc.ctype.iscntrl libc.ctype.isspace libc.ctype.isprint libc.ctype.isgraph libc.ctype.isblank libc.ctype.isalnum
// MODE: run
// EXIT: 0
#include <ctype.h>

/* C23 7.4: exact classification at the class boundaries of the "C" locale:
 * 0x00 and 0x1F are control characters, 0x20 is the space character, 0x7E is
 * the last printing character and 0x7F is again a control character. */
int main(void) {
  /* 0x00: control only. */
  if (!iscntrl(0x00)) return 1;
  if (isspace(0x00) || isprint(0x00) || isgraph(0x00) || isblank(0x00) ||
      isalnum(0x00))
    return 2;
  /* 0x1F: control only. */
  if (!iscntrl(0x1F)) return 3;
  if (isspace(0x1F) || isprint(0x1F) || isgraph(0x1F) || isblank(0x1F))
    return 4;
  /* 0x20: space, blank and printing, but not graphical. */
  if (!isspace(0x20) || !isblank(0x20) || !isprint(0x20)) return 5;
  if (isgraph(0x20) || iscntrl(0x20) || isalnum(0x20)) return 6;
  /* 0x7E: printing and graphical (punctuation), not a control character. */
  if (!isprint(0x7E) || !isgraph(0x7E) || !ispunct(0x7E)) return 7;
  if (iscntrl(0x7E) || isspace(0x7E) || isalnum(0x7E)) return 8;
  /* 0x7F: control only. */
  if (!iscntrl(0x7F)) return 9;
  if (isspace(0x7F) || isprint(0x7F) || isgraph(0x7F) || isblank(0x7F))
    return 10;
  return 0;
}
