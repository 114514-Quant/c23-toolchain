// FEATURES: pp.include-macro
// ORACLE: any
#include <stdio.h>
/* the include operand may itself come from chained macro expansion */
#define H2 "aux/comp2.h"
#define H1 H2
#include H1
int main(void) {
  printf("%d\n", COMP2_VAL);
  return 0;
}
