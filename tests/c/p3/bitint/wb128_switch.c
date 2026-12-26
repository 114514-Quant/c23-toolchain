// FEATURES: lang.type.bitint lang.stmt.switch
// MODE: run
// ORACLE: clang
/* switch on a _BitInt(128) controlling expression. */
#include <stdio.h>
static const char *f(_BitInt(128) v) {
  switch (v) {
    case 0: return "zero";
    case 0x123456789abcdef0123456789abcdefwb: return "big";
    case -1: return "minus";
    default: return "other";
  }
}
int main(void) {
  printf("%s %s %s %s\n", f(0), f(0x123456789abcdef0123456789abcdefwb), f(-1), f(5));
  return 0;
}
