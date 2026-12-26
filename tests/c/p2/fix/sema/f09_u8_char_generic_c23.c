// FEATURES: lang.lex.char-prefix lang.expr.generic
// MODE: run
// CFLAGS: -std=c23
// ORACLE: any
// C23 6.4.4.4p5: a u8-prefixed string literal has type char8_t[] (char8_t is
// unsigned char), so its elements are unsigned char; GCC/clang print "2 2".
#include <stdio.h>
int main(void) {
  printf("%d %d\n",
         _Generic(u8"a"[0], char: 1, unsigned char: 2, default: 0),
         _Generic(u8"b", char*: 1, unsigned char*: 2, default: 0));
  return 0;
}
