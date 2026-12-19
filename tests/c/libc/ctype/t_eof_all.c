// FEATURES: libc.ctype.isalnum libc.ctype.isalpha libc.ctype.isblank libc.ctype.iscntrl libc.ctype.isdigit libc.ctype.isgraph libc.ctype.islower libc.ctype.isprint libc.ctype.ispunct libc.ctype.isspace libc.ctype.isupper libc.ctype.isxdigit libc.ctype.tolower libc.ctype.toupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  if (isalnum(EOF) || isalpha(EOF) || isblank(EOF) || iscntrl(EOF) || isdigit(EOF) ||
      isgraph(EOF) || islower(EOF) || isprint(EOF) || ispunct(EOF) || isspace(EOF) ||
      isupper(EOF) || isxdigit(EOF)) return 1;
  if (tolower(EOF) != EOF || toupper(EOF) != EOF) return 2;
  return 0;
}
