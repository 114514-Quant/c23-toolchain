// FEATURES: pp.if-char-const
#include <stdio.h>
int main(void) {
#if 'A' == 65 && 'a' == 97 && '0' == 48
  printf("c1\n");
#endif
#if 'z' > 'a' && 'A' < 'a'
  printf("c2\n");
#endif
  return 0;
}
