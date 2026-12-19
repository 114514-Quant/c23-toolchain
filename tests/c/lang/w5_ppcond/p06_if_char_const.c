// FEATURES: pp.if-char-const
// MODE: run
// C23 6.10.1: character constants in #if have their ordinary value
#include <stdio.h>
int main(void) {
  int ok = 1;
#if 'A' == 65
#else
  ok = 0;
#endif
#if '\n' == 10 && '\0' == 0 && '\\' == 92
#else
  ok = 0;
#endif
#if 'a' - 'A' == 32
#else
  ok = 0;
#endif
  printf("%d\n", ok);
  return 0;
}
