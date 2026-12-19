// FEATURES: lang.lex.string-lit lang.lex.char-escapes
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  const char *e = "\u00e9";       /* LATIN SMALL LETTER E WITH ACUTE */
  printf("%d %d %d %d\n", (int)strlen(e), (unsigned char)e[0], (unsigned char)e[1], e[2]);
  const char *d = "\U0001F600";   /* GRINNING FACE */
  printf("%d %d %d %d %d\n", (int)strlen(d), (unsigned char)d[0], (unsigned char)d[1], (unsigned char)d[2], (unsigned char)d[3]);
  const char *zh = "\u4e2d";      /* CJK ideograph */
  printf("%d %d %d %d\n", (int)strlen(zh), (unsigned char)zh[0], (unsigned char)zh[1], (unsigned char)zh[2]);
  return 0;
}
