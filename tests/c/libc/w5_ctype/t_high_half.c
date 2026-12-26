// FEATURES: libc.ctype.isalnum libc.ctype.isalpha libc.ctype.isblank libc.ctype.iscntrl libc.ctype.isdigit libc.ctype.isgraph libc.ctype.islower libc.ctype.isprint libc.ctype.ispunct libc.ctype.isspace libc.ctype.isupper libc.ctype.isxdigit libc.ctype.tolower libc.ctype.toupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* C23 7.4: the classification functions accept every int representable as
 * unsigned char. In the "C" locale no value in 0x80-0xFF belongs to any
 * class, and the case mappings fix these values unchanged. */
int main(void) {
  int c;
  for (c = 0x80; c <= 0xFF; c++) {
    if (isalnum(c) || isalpha(c) || isblank(c) || iscntrl(c) || isdigit(c) ||
        isgraph(c) || islower(c) || isprint(c) || ispunct(c) || isspace(c) ||
        isupper(c) || isxdigit(c))
      return 1;
    if (tolower(c) != c || toupper(c) != c) return 2;
  }
  return 0;
}
