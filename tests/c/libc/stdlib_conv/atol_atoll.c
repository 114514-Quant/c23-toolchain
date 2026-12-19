// FEATURES: libc.stdlib.atol libc.stdlib.atoll
// EXIT: 0
#include <stdlib.h>
#include <limits.h>
int main(void) {
  if (atol("9223372036854775807") != LONG_MAX) return 1;
  if (atol("-42") != -42L) return 2;
  if (atoll("-9223372036854775808") != LLONG_MIN) return 3;
  if (atoll("9223372036854775807") != LLONG_MAX) return 4;
  if (atol("0x10") != 0L) return 5;
  return 0;
}
