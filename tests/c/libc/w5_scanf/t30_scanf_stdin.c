// FEATURES: libc.stdio.scanf libc.stdio.stdin
// STDIN: t30_scanf_stdin.stdin
/* scanf reading from stdin */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  double d = 0.0;
  if (scanf("%d %d", &a, &b) != 2 || a != 1 || b != 2) return 1;
  if (scanf("%lf", &d) != 1 || d != 3.5) return 2;
  return 0;
}
