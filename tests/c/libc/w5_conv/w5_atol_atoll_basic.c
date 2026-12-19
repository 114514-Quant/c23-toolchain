// FEATURES: libc.stdlib.atol libc.stdlib.atoll
// EXIT: 0
// C23 7.24.1: atol/strtol and atoll/strtoll equivalence (base 10, no errno).
#include <stdlib.h>
#include <limits.h>
int main(void) {
  if (atol("9223372036854775807") != LONG_MAX) return 1;
  if (atol("-9223372036854775808") != LONG_MIN) return 2;
  if (atol("  +123") != 123) return 3;
  if (atol("1x") != 1) return 4;
  if (atoll("9223372036854775807") != LLONG_MAX) return 5;
  if (atoll("-9223372036854775808") != LLONG_MIN) return 6;
  if (atoll("0") != 0) return 7;
  if (atoll("-1") != -1) return 8;
  if (atoll(" \v\f9") != 9) return 9;
  return 0;
}
