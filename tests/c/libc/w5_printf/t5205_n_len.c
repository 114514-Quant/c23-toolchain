/* C23 7.21.6.1: %n with hh, h, l, ll length modifiers */
// FEATURES: libc.stdio.snprintf
#include <stdio.h>
int main(void) {
  char b[64];
  signed char sc;
  short sh;
  long l;
  long long ll;
  int n;
  int r;
  r = snprintf(b, sizeof b, "abc%hhn", &sc);
  if (r != 3 || sc != 3)
    return 1;
  r = snprintf(b, sizeof b, "abcd%hn", &sh);
  if (r != 4 || sh != 4)
    return 2;
  r = snprintf(b, sizeof b, "abcde%ln", &l);
  if (r != 5 || l != 5)
    return 3;
  r = snprintf(b, sizeof b, "abcdef%lln", &ll);
  if (r != 4 + 2 || ll != 6)
    return 4;
  r = snprintf(b, sizeof b, "ab%ntest", &n);
  if (r != 6 || n != 2)
    return 5;
  return 0;
}
