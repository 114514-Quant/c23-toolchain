// FEATURES: pp.include-quote
// MODE: run
// C23 6.10.2: the "..." form searches relative to the including file
#include <stdio.h>
#include "aux/qa.h"
int main(void) {
  printf("%d\n", QA_VAL);
  return 0;
}
