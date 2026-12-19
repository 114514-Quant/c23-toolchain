// FEATURES: pp.rescan
// MODE: run
// EXIT: 0
// A macro that expands to another macro's name is rescanned and expanded.
#include <stdio.h>
#define F(x) x
#define G F
#define H(x) G(x) + 1
int main(void) {
  printf("%d %d\n", G(7), H(2));
  return 0;
}
