// FEATURES: pp.pragma
// ORACLE: any
// C23 6.10.9p1: a #pragma whose tokens are not recognized is ignored; the
// program still compiles and runs.
#include <stdio.h>
#pragma some_unknown_pragma_name tokens here
#pragma another one with "strings and spaces"
int main(void) {
  puts("ok");
  return 0;
}
