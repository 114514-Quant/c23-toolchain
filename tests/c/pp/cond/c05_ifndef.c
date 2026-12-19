// FEATURES: pp.ifdef
// ORACLE: any
#define DEFINED_M
#include <stdio.h>
int main(void) {
#ifndef DEFINED_M
  printf("absent\n");
#else
  printf("present\n");
#endif
#ifndef MISSING_N
  printf("missing-ok\n");
#endif
  return 0;
}
