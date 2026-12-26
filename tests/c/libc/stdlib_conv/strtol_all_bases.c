// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
int main(void) {
  int b;
  for (b = 2; b <= 36; b++)
    if (strtol("10", 0, b) != (long)b) return b;
  if (strtol("0", 0, 2) != 0L) return 40;
  if (strtol("1", 0, 36) != 1L) return 41;
  return 0;
}
