// FEATURES: pp.if-char-const
#include <stdio.h>
int main(void) {
#if '\n' == 10 && '\t' == 9 && '\0' == 0 && '\\' == 92 && '\'' == 39
  printf("e1\n");
#endif
#if '\x41' == 65 && '\7' == 7 && '\101' == 65
  printf("oct\n");
#endif
  return 0;
}
