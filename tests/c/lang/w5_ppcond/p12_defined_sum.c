// FEATURES: pp.defined
// MODE: run
// C23 6.10.1: the 1/0 result of defined participates in the controlling expression
#define ONE
#include <stdio.h>
int main(void) {
#if defined(ONE) + defined(TWO) == 1
  puts("sum1");
#endif
#if defined ONE && !defined TWO
  puts("and-not");
#endif
  return 0;
}
