/* C23 7.21.6.1: %s and %c edge cases */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%.0s|", "abc");
  if (r != 1 || b[0] != '|')
    return 1;
  r = snprintf(b, sizeof b, "%.2s", "abc");
  if (r != 2 || b[0] != 'a' || b[1] != 'b')
    return 2;
  r = snprintf(b, sizeof b, "%10s|", "ab");
  if (r != 11 || b[0] != ' ')
    return 3;
  r = snprintf(b, sizeof b, "%-10s|", "ab");
  if (r != 11 || b[0] != 'a' || b[9] != ' ' || b[10] != '|')
    return 4;
  r = snprintf(b, sizeof b, "%5.1s", "xyz");
  if (r != 5 || b[4] != 'x')
    return 5;
  r = snprintf(b, sizeof b, "%c", 'Z');
  if (r != 1 || b[0] != 'Z')
    return 6;
  r = snprintf(b, sizeof b, "%5c|", 'q');
  if (r != 6 || b[4] != 'q' || b[5] != '|')
    return 7;
  return 0;
}
