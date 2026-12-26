// FEATURES: lang.lex.char-prefix lang.expr.generic
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// C11 6.4.4.4: a u8-prefixed string literal has type char[] (no char8_t before
// C23), so its elements are plain char; GCC/clang print "1 1".
#include <stdio.h>
int main(void) {
  printf("%d %d\n",
         _Generic(u8"a"[0], char: 1, unsigned char: 2, default: 0),
         _Generic(u8"b", char*: 1, unsigned char*: 2, default: 0));
  return 0;
}
