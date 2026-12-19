// FEATURES: pp.if-char-const
#include <stdio.h>
int main(void) {
#if 'A' + 1 == 'B' && 'z' - 'a' == 25 && '9' - '0' == 9
  printf("m\n");
#endif
#if '\0' == 0 && ' ' == 32 && '~' == 126
  printf("m2\n");
#endif
  return 0;
}
