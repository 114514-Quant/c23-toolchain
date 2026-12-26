// FEATURES: pp.nesting
// MODE: run
// C23 6.10.1: a skipped group is not processed, only scanned for nesting directives
#include <stdio.h>
int main(void) {
#if 0
  this is complete garbage !!!
#include "definitely_missing_aux_file.h"
#include "also_missing.h"
  #error should not fire
#endif
  puts("survived");
  return 0;
}
