// FEATURES: lang.diag.wall
// CFLAGS: -Wall -Wextra -pedantic
// NODIAG: warning
// NODIAG: error
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
