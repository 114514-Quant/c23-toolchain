// FEATURES: lang.decl.inline
// ORACLE: any
#include <stdio.h>
static inline int sq(int x) { return x * x; }
int main(void) {
  printf("%d %d\n", sq(6), sq(7));
  return 0;
}
