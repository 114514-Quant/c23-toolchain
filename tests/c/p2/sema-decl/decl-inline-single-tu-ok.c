// FEATURES: lang.decl.inline
// ORACLE: none
// (no oracle: C23 6.7.4p7 -- an inline definition without `extern` provides no external
// definition and it is unspecified whether a call uses it; gcc -O0 emits an external call
// and fails to link.  c23cc emits the inline definition as a weak symbol, so the call links.)
// A bare inline definition is usable for calls in the same TU (c23cc behaviour).
#include <stdio.h>
inline int sq(int x) { return x * x; }
int main(void) {
  printf("%d\n", sq(6));
  return 0;
}
