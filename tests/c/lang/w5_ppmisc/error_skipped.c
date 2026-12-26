// FEATURES: pp.error
// ORACLE: any
// C23 6.10.2p8: directives inside a skipped conditional group are not
// processed, so this #error must be ignored.
#include <stdio.h>
int main(void) {
#if 0
#error never happens
#endif
  puts("ok");
  return 0;
}
