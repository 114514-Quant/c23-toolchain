// FEATURES: lang.diag.options
// CFLAGS: -O0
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
