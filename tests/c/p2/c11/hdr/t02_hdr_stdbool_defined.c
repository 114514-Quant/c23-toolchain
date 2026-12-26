// FEATURES: lang.std.c11-header-macros lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// <stdbool.h> also defines the "are defined" macro to 1 (C11 7.16).
#include <stdbool.h>
#include <stdio.h>
int main(void) {
#ifdef __bool_true_false_are_defined
  printf("%d\n", __bool_true_false_are_defined);
#else
  printf("missing\n");
#endif
  return 0;
}

