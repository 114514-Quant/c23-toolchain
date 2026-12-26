// FEATURES: pp.warning
// ORACLE: any
// C23 6.10.2p8: a #warning inside a skipped group is not processed.
#include <stdio.h>
int main(void) {
#ifdef NOTHING_DEFINED
#warning not reached
#endif
  puts("ok");
  return 0;
}
