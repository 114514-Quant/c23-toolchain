// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %[ scanning sets */
#include <stdio.h>
static int eq(const char *a, const char *b) {
  int i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0) return a[i] == 0;
  return 0;
}
int main(void) {
  char s[16];
  if (sscanf("abc123", "%[abc]", s) != 1 || !eq(s, "abc")) return 1;
  if (sscanf("abcd", "%[a-c]", s) != 1 || !eq(s, "abc")) return 2;
  if (sscanf("12a", "%[0-9]", s) != 1 || !eq(s, "12")) return 3;
  if (sscanf("abcdef", "%3[a-f]", s) != 1 || !eq(s, "abc")) return 4;
  /* no match at the start is a matching failure */
  if (sscanf("ba", "%[a]", s) != 0) return 5;
  if (sscanf("ABC", "%[a-z]", s) != 0) return 6;
  /* input failure at EOF */
  if (sscanf("", "%[a]", s) != EOF) return 7;
  /* the set may contain white space */
  if (sscanf("a b", "%[a ]", s) != 1 || !eq(s, "a ")) return 8;
  /* a set may be followed by a literal */
  if (sscanf("abx", "%[a-c]x", s) != 1 || !eq(s, "ab")) return 9;
  return 0;
}
