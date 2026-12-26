// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  char s[16] = {0};
  /* conversion stops at the first non-matching character */
  if (sscanf("12ab34", "%d%d", &a, &b) != 1 || a != 12) return 1;
  /* the rest is still readable after skipping the bad part */
  if (sscanf("12a34", "%d%*c%d", &a, &b) != 2) return 2;
  if (a != 12 || b != 34) return 3;
  /* %s stops at whitespace only */
  if (sscanf("12ab34", "%d%s", &a, s) != 2) return 4;
  if (s[0] != 'a' && s[0] != 'b') return 5;
  return 0;
}
