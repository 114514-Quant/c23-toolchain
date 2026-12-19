// FEATURES: libc.stddef.unreachable lang.stmt.return
// MODE: run
#include <stddef.h>

static int only_positive(int x) {
  if (x > 0) return x;
  unreachable(); /* never reached for x > 0 */
}

int main(void) {
  if (only_positive(1) != 1) return 1;
  if (only_positive(42) != 42) return 2;
  return 0;
}
