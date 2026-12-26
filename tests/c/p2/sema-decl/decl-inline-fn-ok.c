// FEATURES: lang.decl.inline
// ORACLE: gcc
// static inline at file scope is a valid definition.
#include <stdio.h>
static inline int sq(int x) { return x * x; }
int main(void) {
  printf("%d\n", sq(7));
  return 0;
}
