// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %s conversion */
#include <stdio.h>
static int eq(const char *a, const char *b) {
  int i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0) return a[i] == 0;
  return 0;
}
int main(void) {
  char s[16];
  s[0] = 0;
  if (sscanf("hello world", "%s", s) != 1 || !eq(s, "hello")) return 1;
  if (sscanf("  abc  ", "%s", s) != 1 || !eq(s, "abc")) return 2;
  if (sscanf("abcdef", "%3s", s) != 1 || !eq(s, "abc")) return 3;
  if (sscanf("ab", "%3s", s) != 1 || !eq(s, "ab")) return 4;
  if (sscanf("a", "%s", s) != 1 || !eq(s, "a")) return 5;
  /* leading white space is skipped */
  if (sscanf("   x", "%s", s) != 1 || s[0] != 'x' || s[1] != 0) return 6;
  /* the field is terminated */
  if (sscanf("abcdef", "%2s", s) != 1 || !eq(s, "ab")) return 7;
  /* white-space-only input is an input failure */
  if (sscanf("   ", "%s", s) != EOF) return 8;
  /* two consecutive conversions */
  if (sscanf("ab cd", "%s %s", s, s + 4) != 2 || !eq(s, "ab") || !eq(s + 4, "cd")) return 9;
  return 0;
}
