// FEATURES: pp.error pp.nesting
// ORACLE: any
// C23 6.10.2p8: nested skipped groups stay skipped; the inner #error is ignored.
#include <stdio.h>
int main(void) {
#if 1
  puts("outer taken");
#if 0
#error inner skipped
#ifdef NOTHING
#error also skipped
#endif
#endif
#endif
  return 0;
}
