// FEATURES: libc.stdlib.atoi
// EXIT: 0
#include <stdlib.h>
#include <limits.h>
int main(void) {
  if (atoi("  -123xyz") != -123) return 1;
  if (atoi("0x10") != 0) return 2;
  if (atoi("") != 0) return 3;
  if (atoi("+7") != 7) return 4;
  if (atoi("2147483647") != INT_MAX) return 5;
  if (atoi("-2147483648") != INT_MIN) return 6;
  if (atoi("0") != 0) return 7;
  if (atoi("-0") != 0) return 8;
  return 0;
}
