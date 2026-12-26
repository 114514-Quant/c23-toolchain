// FEATURES: pp.elifdef lang.diag.pedantic
// MODE: run
// CFLAGS: -std=gnu11 -pedantic
// DIAG: before C23 is a GCC extension
#include <stdio.h>
#define B
int main(void) {
#ifdef A
  printf("a\n");
#elifdef B
  printf("b\n");
#endif
  return 0;
}
