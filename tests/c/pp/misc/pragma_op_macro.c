// FEATURES: pp.pragma-op
// ORACLE: any
#include <stdio.h>
/* the classic DO_PRAGMA idiom: stringize then _Pragma */
#define DO_PRAGMA(x) _Pragma(#x)
DO_PRAGMA(GCC diagnostic push)
DO_PRAGMA(GCC diagnostic pop)
DO_PRAGMA(STDC FP_CONTRACT OFF)
int main(void) {
  puts("pragma macro ok");
  return 0;
}
