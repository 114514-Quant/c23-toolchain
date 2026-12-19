// FEATURES: lang.decl.attributes lang.decl.attr-std
// MODE: run
// ORACLE: any
#include <stdio.h>
[[deprecated]] int old_add(int a, int b) { return a + b; }
[[deprecated("use v2")]] int old_mul(int a, int b) { return a * b; }
int main(void) {
  printf("%d %d\n", old_add(2, 3), old_mul(2, 3));
  return 0;
}
