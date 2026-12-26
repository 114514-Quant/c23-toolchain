// FEATURES: libc.stdio.scanf libc.stdio.stdin libc.stdio.EOF
// STDIN: scan_stdin_eof.stdin
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* consume the whole input */
  if (scanf("%d %d", &a, &b) != 2 || a != 1 || b != 2) return 1;
  /* input exhausted: input failure reports EOF */
  if (scanf("%d", &a) != EOF) return 2;
  /* whitespace-only remainder is still an input failure for %d */
  if (scanf("%d", &a) != EOF) return 3;
  return 0;
}
