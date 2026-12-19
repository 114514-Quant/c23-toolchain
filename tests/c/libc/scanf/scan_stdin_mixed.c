// FEATURES: libc.stdio.scanf libc.stdio.stdin
// STDIN: scan_stdin_mixed.stdin
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0;
  double d = 0.0;
  char s[16] = {0};
  if (scanf("%d %lf %s", &a, &d, s) != 3) return 1;
  if (a != -5) return 2;
  if (d != 0.75) return 3;
  if (s[0] != 'e' || s[1] != 'n' || s[2] != 'd' || s[3] != 0) return 4;
  /* a second call continues where the first stopped */
  if (scanf("%d", &a) != 1 || a != 9) return 5;
  return 0;
}
