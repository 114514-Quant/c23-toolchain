// FEATURES: pp.pragma-once
// ORACLE: any
#include <stdio.h>
#include "aux/once.h"
#include "aux/once.h"
#include "aux/once_wrap.h"
int main(void) {
  /* ONCE_TWICE would be defined if the second inclusion were processed */
  printf("%d\n", ONCE_SEEN);
#ifdef ONCE_TWICE
  puts("included twice");
#endif
  return 0;
}
