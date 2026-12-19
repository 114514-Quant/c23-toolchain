// FEATURES: libc.stddef.unreachable lang.stmt.return lang.stmt.if
// MODE: run
// C23 §7.21.1: unreachable() — undefined behavior if reached; used to mark
// impossible branches.
#include <stddef.h>

static int only_positive(int x) {
  if (x > 0) return x;
  unreachable(); /* never reached for x > 0 */
}

static int classify(int x) {
  switch (x % 2) {
    case 0: return 100;
    case 1: return 200;
  }
  unreachable();
}

int main(void) {
  if (only_positive(1) != 1) return 1;
  if (only_positive(42) != 42) return 2;
  if (classify(4) != 100) return 3;
  if (classify(7) != 200) return 4;
  return 0;
}
