// FEATURES: pp.pragma-op pp.stringize
// ORACLE: any
// C23 6.10.11p1: _Pragma is typically wrapped in a macro; the macro argument is
// stringized with # and then destringized by _Pragma.
#include <stdio.h>
#define DO_PRAGMA(x) _Pragma(#x)
DO_PRAGMA(STDC FP_CONTRACT OFF)
DO_PRAGMA(another_unknown_pragma)
int main(void) {
  puts("ok");
  return 0;
}
