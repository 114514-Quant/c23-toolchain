// FEATURES: pp.has-include
// MODE: run
// C23 6.10.2: __has_include selects between alternative headers
#include <stdio.h>
#if __has_include("aux/qa.h")
#include "aux/qa.h"
#define SELECTED 1
#else
#include "aux/qb.h"
#define SELECTED 2
#endif
int main(void) {
  printf("%d %d\n", SELECTED, QA_VAL);
  return 0;
}
