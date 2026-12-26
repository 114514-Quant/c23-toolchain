// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static long scale(int v, long factor);
static long scale(int v, long factor) { return v * factor; }
int main(void) {
  printf("%ld\n", scale(6, 7L));
  return 0;
}
