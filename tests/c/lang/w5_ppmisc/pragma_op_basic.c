// FEATURES: pp.pragma-op
// ORACLE: any
// C23 6.10.11p1: the _Pragma operator destringizes its operand and processes
// the tokens as if they appeared in a #pragma directive; unknown pragmas are
// ignored.
#include <stdio.h>
_Pragma("STDC FP_CONTRACT OFF")
_Pragma("an_unknown_pragma 1 2 3")
int main(void) {
  puts("ok");
  return 0;
}
