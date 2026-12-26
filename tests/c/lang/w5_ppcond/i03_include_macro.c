// FEATURES: pp.include-macro
// MODE: run
// C23 6.10.2: the header name may be the result of macro replacement
#include <stdio.h>
#define QHDR "aux/qb.h"
#include QHDR
int main(void) {
  printf("%d\n", QB_VAL);
  return 0;
}
