// FEATURES: lang.std.c11-header-macros lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// <stdalign.h> defines __alignas_is_defined and __alignof_is_defined as 1.
#include <stdalign.h>
#include <stdio.h>
int main(void) {
#ifdef __alignas_is_defined
  printf("%d ", __alignas_is_defined);
#else
  printf("0 ");
#endif
#ifdef __alignof_is_defined
  printf("%d\n", __alignof_is_defined);
#else
  printf("0\n");
#endif
  return 0;
}

