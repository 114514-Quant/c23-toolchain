// FEATURES: libc.stdlib.atoi
// EXIT: 0
// C23 7.24.1: atoi(nptr) is equivalent to (int)strtol(nptr, NULL, 10).
#include <stdlib.h>
#include <limits.h>
int main(void) {
  if (atoi("42") != 42) return 1;
  if (atoi("  \t\n\v\f\r-17") != -17) return 2; /* all six whitespace chars */
  if (atoi("+123abc") != 123) return 3;         /* trailing garbage ignored */
  if (atoi("abc") != 0) return 4;               /* no conversion */
  if (atoi("") != 0) return 5;
  if (atoi("-0") != 0) return 6;
  if (atoi("0000000000000000000000000000000000000007") != 7) return 7;
  if (atoi("2147483647") != INT_MAX) return 8;
  if (atoi("-2147483648") != INT_MIN) return 9;
  if (atoi("+2147483647") != INT_MAX) return 10;
  if (atoi(" \t+0") != 0) return 11;
  return 0;
}
