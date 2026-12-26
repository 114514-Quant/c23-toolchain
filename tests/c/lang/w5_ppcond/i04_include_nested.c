// FEATURES: pp.include-quote
// MODE: run
// C23 6.10.2: included files may include further files
#include <stdio.h>
#include "aux/chain_a.h"
int main(void) {
  printf("%d%d%d\n", CHAIN_A, CHAIN_B, CHAIN_C);
  return 0;
}
