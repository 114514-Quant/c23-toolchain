// FEATURES: libc.stdlib.strtol libc.stdlib.strtoul libc.stdlib.strtoll libc.stdlib.strtoull
// EXIT: 0
#include <stdlib.h>
int main(void) {
  if (strtol("42", 0, 10) != 42L) return 1;
  if (strtol("  -26", 0, 0) != -26L) return 2;
  if (strtoul("18446744073709551615", 0, 10) != 18446744073709551615UL) return 3;
  if (strtoll("-9223372036854775808", 0, 10) != -9223372036854775807LL - 1) return 4;
  if (strtoull("0x10", 0, 16) != 16ULL) return 5;
  if (strtol("abc", 0, 10) != 0L) return 6;
  return 0;
}
