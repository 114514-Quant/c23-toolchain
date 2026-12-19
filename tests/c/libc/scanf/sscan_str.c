// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  char s[16] = {0}, t[16] = {0};
  /* %s skips leading whitespace and stops at whitespace */
  if (sscanf("  hello world ", "%s %s", s, t) != 2) return 1;
  if (s[0] != 'h' || s[1] != 'e' || s[2] != 'l' || s[3] != 'l' || s[4] != 'o' || s[5] != 0) return 2;
  if (t[0] != 'w' || t[1] != 'o' || t[2] != 'r' || t[3] != 'l' || t[4] != 'd' || t[5] != 0) return 3;
  /* %s reads a full word, digits included */
  if (sscanf("ab12cd", "%s", s) != 1) return 4;
  if (s[0] != 'a' || s[5] != 'd' || s[6] != 0) return 5;
  /* %s stops at a NUL-terminated end of string */
  if (sscanf("x", "%s", s) != 1 || s[0] != 'x' || s[1] != 0) return 6;
  return 0;
}
