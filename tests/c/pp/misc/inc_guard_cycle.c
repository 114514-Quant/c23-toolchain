// FEATURES: pp.include-guard
// ORACLE: any
#include <stdio.h>
#include "aux/cyc_a.h"
#include "aux/cyc_b.h"
int main(void) {
  /* a.h <-> b.h include each other; guards stop the cycle */
  printf("%d %d\n", CYC_A, CYC_B);
  return 0;
}
