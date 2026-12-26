// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
static int check(int x) {
  if (x < 10)
    return x;
  __builtin_unreachable();
}
int main(void) {
  printf("%d\n", check(5));
  return 0;
}
