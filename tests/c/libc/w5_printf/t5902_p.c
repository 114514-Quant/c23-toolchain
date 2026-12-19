/* C23 7.21.6.1: %p pointer format */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
int main(void) {
  char b[32];
  int x = 0;
  int r;
  r = snprintf(b, sizeof b, "%p", (void *)&x);
  if (r < 2)
    return 1;
  r = snprintf(b, sizeof b, "%p", (void *)0);
  if (r < 2)
    return 2;
  return 0;
}
