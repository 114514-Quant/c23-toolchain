// FEATURES: libc.stdio.scanf libc.stdio.stdin
// STDIN: scan_stdin_basic.stdin
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* scanf reads from stdin */
  if (scanf("%d %d", &a, &b) != 2) return 1;
  if (a != 17 || b != 34) return 2;
  return 0;
}
