// FEATURES: pp.ifdef
// MODE: run
// C23 6.10.1: #ifdef/#ifndef take their branches on macro definedness
#define DEFINED_MACRO 1
#include <stdio.h>
int main(void) {
#ifdef DEFINED_MACRO
  printf("a%d\n", 1);
#endif
#ifndef MISSING_MACRO_XYZ
  printf("b%d\n", 2);
#endif
#ifdef MISSING_MACRO_XYZ
  printf("c%d\n", 3);
#endif
#ifndef DEFINED_MACRO
  printf("d%d\n", 4);
#endif
  return 0;
}
