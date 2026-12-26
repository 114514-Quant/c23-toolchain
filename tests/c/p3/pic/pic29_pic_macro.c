// FEATURES: lang.std.c23-mode
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int main(void) {
#ifdef __PIC__
  printf("pic %d\n", __PIC__);
#else
  printf("no pic\n");
#endif
  return 0;
}
