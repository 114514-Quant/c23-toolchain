// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: ']' '-' and '^' inside scanning sets */
#include <stdio.h>
static int eq(const char *a, const char *b) {
  int i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0) return a[i] == 0;
  return 0;
}
int main(void) {
  char s[16];
  /* a ']' right after '[' (or after '^') is a member */
  if (sscanf("]x", "%[]]", s) != 1 || !eq(s, "]")) return 1;
  if (sscanf("]x", "%[^]x]", s) != 0) return 2;
  if (sscanf("a]b", "%[^]]", s) != 1 || !eq(s, "a")) return 3;
  /* '-' as the first or last character is a literal member */
  if (sscanf("-a-b", "%[-a]", s) != 1 || !eq(s, "-a-")) return 4;
  if (sscanf("a-b", "%[a-]", s) != 1 || !eq(s, "a-")) return 5;
  /* a range */
  if (sscanf("zab", "%[^a-c]", s) != 1 || !eq(s, "z")) return 6;
  if (sscanf("abxcd", "%[a-cx]", s) != 1 || !eq(s, "abxc")) return 7;
  /* '^' that is not first is a literal member */
  if (sscanf("a^b", "%[a^b]", s) != 1 || !eq(s, "a^b")) return 8;
  /* an empty scan list is not a valid conversion; skip */
  return 0;
}
