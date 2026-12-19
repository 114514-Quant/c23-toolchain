// FEATURES: pp.pragma-op
// ORACLE: any
#include <stdio.h>
/* _Pragma takes a single string literal; unknown pragmas are ignored */
_Pragma("STDC FP_CONTRACT OFF")
_Pragma("unknown pragma string")
int main(void) {
  puts("pragma op ok");
  return 0;
}
