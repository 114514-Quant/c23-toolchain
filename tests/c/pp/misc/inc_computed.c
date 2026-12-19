// FEATURES: pp.include-macro
// ORACLE: any
#include <stdio.h>
/* computed includes: the directive line is macro-expanded first */
#define HDR_NAME "aux/comp.h"
#include HDR_NAME
#define SYS_HDR <limits.h>
#include SYS_HDR
int main(void) {
  printf("%d %d\n", COMP_VAL, INT_MAX);
  return 0;
}
