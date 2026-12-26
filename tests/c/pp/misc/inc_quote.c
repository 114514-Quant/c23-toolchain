// FEATURES: pp.include-quote
// ORACLE: any
#include <stdio.h>
#include "aux/inc_a.h"
int main(void) {
  /* aux/inc_a.h defines A_VALUE and itself includes "inc_b.h" */
  printf("%d\n", A_VALUE + B_VALUE);
  return 0;
}
