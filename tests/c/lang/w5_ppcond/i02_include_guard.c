// FEATURES: pp.include-guard
// MODE: run
// C23 6.10.2: a guarded header can be included repeatedly without effect
#include <stdio.h>
#include "aux/guarded.h"
#include "aux/guarded.h"
#include "aux/guarded.h"
int main(void) {
  printf("%d\n", GUARD_VAL);
  return 0;
}
