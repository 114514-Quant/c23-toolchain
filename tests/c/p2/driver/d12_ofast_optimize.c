// FEATURES: lang.diag.options
// CFLAGS: -Ofast
// ORACLE: none
#include <stdio.h>
int main(void) {
#ifdef __OPTIMIZE__
  printf("optimize\n");
#else
  printf("no-optimize\n");
#endif
  return 0;
}
