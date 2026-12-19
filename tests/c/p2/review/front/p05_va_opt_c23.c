// FEATURES: pp.va-opt lang.std.c23-mode
// C23 6.10.4.1 __VA_OPT__: omitted with an empty __VA_ARGS__ expands to
// nothing, so ADD(1) is (1) and ADD(1,2) is (1 + 2).
// MODE: run
#include <stdio.h>
#define ADD(a, ...) (a __VA_OPT__(+ __VA_ARGS__))
int main(void) {
  printf("%d %d\n", ADD(1), ADD(1, 2));
  return 0;
}
