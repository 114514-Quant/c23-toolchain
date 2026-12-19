// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  char s[16] = {0};
  /* %[...] matches the given set */
  if (sscanf("abc123", "%[abc]", s) != 1) return 1;
  if (s[0] != 'a' || s[2] != 'c' || s[3] != 0) return 2;
  /* negated set: reads until a member of the set */
  if (sscanf("abc123", "%[^0-9]", s) != 1) return 3;
  if (s[0] != 'a' || s[2] != 'c' || s[3] != 0) return 4;
  /* a ']' immediately after '[' (or after '^') is a member of the set */
  if (sscanf("]x", "%[]]", s) != 1) return 5;
  if (s[0] != ']' || s[1] != 0) return 6;
  if (sscanf("]x", "%[^]x]", s) != 0) return 7; /* ']' is in the set, no match */
  /* '-' as first or last character is a literal member */
  if (sscanf("-a-b", "%[-ab]", s) != 1) return 8;
  if (s[0] != '-' || s[3] != 'b' || s[4] != 0) return 9;
  /* width limits the scan */
  if (sscanf("abcdef", "%3[a-f]", s) != 1) return 10;
  if (s[0] != 'a' || s[2] != 'c' || s[3] != 0) return 11;
  /* no match at the start is a matching failure */
  if (sscanf("123", "%[a-z]", s) != 0) return 12;
  return 0;
}
