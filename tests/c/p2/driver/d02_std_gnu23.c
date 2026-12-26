// FEATURES: lang.std.c23-mode
// CFLAGS: -std=gnu23
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("%ld\n", (long)__STDC_VERSION__);
#ifdef __STRICT_ANSI__
  printf("strict\n");
#else
  printf("gnu\n");
#endif
  return 0;
}
