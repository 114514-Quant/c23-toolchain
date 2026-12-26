// FEATURES: pp.include-guard
// ORACLE: any
#include <stdio.h>
#include "aux/guarded.h"
#include "aux/guarded.h"
#include "aux/guarded.h"
int main(void) {
  /* body ran once; the guard's #else branch ran on the later inclusions */
  printf("%d %d\n", GUARDED_BODY, GUARDED_SKIPPED);
  return 0;
}
