// FEATURES: lang.gnu.builtins
// ORACLE: gcc
#include <stdio.h>
#define FOUR(a) a a a a
#define STEP printf("%d\n", __builtin_popcount(x));
int main(void) {
  volatile unsigned x = 42;
  FOUR(FOUR(FOUR(STEP)))
  FOUR(FOUR(FOUR(STEP)))
  FOUR(FOUR(FOUR(STEP)))
  return 0;
}
