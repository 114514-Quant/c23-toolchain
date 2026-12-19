// FEATURES: pp.pragma-once
// ORACLE: any
#include <stdio.h>
/* the same file reached through two different include paths is still included once */
#include "aux/sub/once_deep.h"
#include "aux/sub/once_wrap2.h"
int main(void) {
  printf("%d\n", DEEP_SEEN);
#ifdef DEEP_TWICE
  puts("deep twice");
#endif
  return 0;
}
