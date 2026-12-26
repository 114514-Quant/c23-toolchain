// FEATURES: lang.lex.string-lit
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", "a\tb"[0]);
  printf("%d\n", "a\tb"[1]);
  printf("%d\n", "a\tb"[2]);
  printf("%d\n", "\x41"[0]);
  printf("%d\n", "\101"[0]);
  printf("%d\n", (int)sizeof("\u00e9") - 1);
  printf("%d\n", (int)sizeof("\U0001F600") - 1);
  printf("%d\n", (unsigned char)"\U0001F600"[0]);
  printf("%d\n", (unsigned char)"\U0001F600"[1]);
  return 0;
}
