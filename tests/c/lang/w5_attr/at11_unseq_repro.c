// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: [[reproducible]] and [[unsequenced]] on functions with internal
// linkage and no observable side effects.
// ORACLE: any
#include <stdio.h>
[[reproducible]] int twice(int x) { return x * 2; }
[[unsequenced]] [[reproducible]] int quad(int x) { return x * 4; }
int main(void) {
  printf("%d %d\n", twice(5), quad(3));
  return 0;
}
