// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  char s[16] = {0}, t[16] = {0};
  int a = 0;
  /* width limits characters stored, NUL is appended */
  if (sscanf("abcdefgH", "%7s", s) != 1) return 1;
  if (s[0] != 'a' || s[6] != 'g' || s[7] != 0) return 2;
  /* the rest of the input is still available to the next conversion */
  if (sscanf("abcdefgH", "%7s%s", s, t) != 2) return 3;
  if (s[0] != 'a' || s[6] != 'g' || s[7] != 0) return 4;
  if (t[0] != 'H' || t[1] != 0) return 5;
  /* width 1 */
  if (sscanf("xyz", "%1s", s) != 1 || s[0] != 'x' || s[1] != 0) return 6;
  /* width does not count a skipped leading whitespace separator */
  if (sscanf("a b", "%1s%s", s, t) != 2 || s[0] != 'a' || t[0] != 'b') return 7;
  return 0;
}
