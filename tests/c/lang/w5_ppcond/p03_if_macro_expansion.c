// FEATURES: pp.if
// MODE: run
// C23 6.10.1: macro expansion happens before the controlling expression is evaluated
#define A B
#define B 42
#define EMPTY
#define X 1 EMPTY
#include <stdio.h>
int main(void) {
#if A == 42
  puts("expand");
#endif
#if X
  puts("x-true");
#endif
  return 0;
}
