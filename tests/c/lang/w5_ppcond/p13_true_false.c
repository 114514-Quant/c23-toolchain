// FEATURES: pp.if
// MODE: run
// C23 6.10.1: in #if, true and false are replaced by 1 and 0, other identifiers by 0
#include <stdio.h>
int main(void) {
  int ok = 1;
#if true == 1 && false == 0
#else
  ok = 0;
#endif
#if true && !false
#else
  ok = 0;
#endif
#if other_identifier == 0
#else
  ok = 0;
#endif
  printf("%d\n", ok);
  return 0;
}
