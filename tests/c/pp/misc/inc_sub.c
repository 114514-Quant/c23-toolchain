// FEATURES: pp.include-quote
// ORACLE: any
#include <stdio.h>
/* aux/sub/deep.h includes "deep2.h", resolved relative to aux/sub/ */
#include "aux/sub/deep.h"
int main(void) {
  printf("%d %d\n", DEEP_1, DEEP_2);
  return 0;
}
