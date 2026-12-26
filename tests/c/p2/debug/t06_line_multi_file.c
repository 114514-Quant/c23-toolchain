// FEATURES: lang.debug.line-table
// CFLAGS: -g
// FILES: aux/t06_aux.c
#include <stdio.h>

int helper(int v);

int main(void) {
  printf("%d\n", helper(21));
  return 0;
}
