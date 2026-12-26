// FEATURES: pp.nesting
// MODE: run
// C23 6.10.1: conditional groups nest; each #if needs its own #endif
#define LEVEL1
#include <stdio.h>
int main(void) {
#if defined LEVEL1
#ifdef LEVEL1
  puts("inner-taken");
#endif
#if 0
#ifdef WHATEVER
  puts("never");
#endif
#endif
  puts("after");
#endif
  return 0;
}
