// FEATURES: pp.if pp.nesting
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 0
  ) ( } ] ] }
  int this is + not - valid = C but lexes;
  "a string" 'c' 42 3.14
  #define SHOULD_NOT_BE_DEFINED 1
  #ifdef WHATEVER
  #endif
#endif
#ifdef SHOULD_NOT_BE_DEFINED
  printf("BAD\n");
#endif
  printf("after\n");
  return 0;
}
