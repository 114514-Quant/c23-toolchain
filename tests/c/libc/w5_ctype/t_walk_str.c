// FEATURES: libc.ctype.isalnum libc.ctype.isalpha libc.ctype.isdigit libc.ctype.isspace libc.ctype.ispunct libc.ctype.isupper libc.ctype.islower libc.ctype.isblank libc.ctype.iscntrl libc.ctype.isgraph libc.ctype.isprint libc.ctype.isxdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* Walks the string "Az9 -\t\n" character by character and checks the exact
 * class of every member (C23 7.4, "C" locale). */
int main(void) {
  static const char s[8] = {'A', 'z', '9', ' ', '-', '\t', '\n', '\0'};
  int i;
  for (i = 0; i < 7; i++) {
    int c = s[i];
    /* every member: printable or control, never both */
    if (!!isprint(c) == !!iscntrl(c)) return 1;
    /* every member: graphical iff printable and not space */
    if (!!isgraph(c) != (!!isprint(c) && c != ' ')) return 2;
  }
  /* 'A': uppercase letter and hexadecimal digit */
  if (!isupper(s[0]) || !isalpha(s[0]) || !isalnum(s[0]) || !isxdigit(s[0]))
    return 3;
  if (islower(s[0]) || isdigit(s[0]) || ispunct(s[0]) || isspace(s[0]))
    return 4;
  /* 'z': lowercase letter, not a hexadecimal digit */
  if (!islower(s[1]) || !isalpha(s[1]) || !isalnum(s[1])) return 5;
  if (isupper(s[1]) || isxdigit(s[1]) || isdigit(s[1])) return 6;
  /* '9': digit and hexadecimal digit */
  if (!isdigit(s[2]) || !isalnum(s[2]) || !isxdigit(s[2])) return 7;
  if (isalpha(s[2]) || isupper(s[2]) || islower(s[2])) return 8;
  /* ' ': blank whitespace, printable, not graphical */
  if (!isspace(s[3]) || !isblank(s[3]) || !isprint(s[3]) || isgraph(s[3]))
    return 9;
  /* '-': punctuation */
  if (!ispunct(s[4]) || !isgraph(s[4]) || isalnum(s[4]) || isspace(s[4]))
    return 10;
  /* '\t': blank control whitespace, not printable */
  if (!isspace(s[5]) || !isblank(s[5]) || !iscntrl(s[5]) || isprint(s[5]))
    return 11;
  /* '\n': control whitespace, not blank, not printable */
  if (!isspace(s[6]) || !iscntrl(s[6]) || isblank(s[6]) || isprint(s[6]))
    return 12;
  return 0;
}
