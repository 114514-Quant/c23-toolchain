// FEATURES: lang.gnu.builtins
// __builtin_abs / __builtin_labs map to the library functions
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", __builtin_abs(-5), __builtin_abs(0), __builtin_abs(7));
  long l = -1234567890L;
  printf("%ld\n", __builtin_labs(l));
  return 0;
}
