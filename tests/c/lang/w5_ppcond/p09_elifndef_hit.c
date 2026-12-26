// FEATURES: pp.elifdef
// MODE: run
// C23 6.10.1: #elifndef is taken when the macro is not defined
#define DEFINED_ONE
#include <stdio.h>
int main(void) {
#ifndef DEFINED_ONE
  puts("A");
#elifndef MISSING_ONE
  puts("B");
#endif
#ifdef MISSING_ONE
  puts("C");
#elifndef MISSING_ONE
  puts("D");
#else
  puts("E");
#endif
  return 0;
}
