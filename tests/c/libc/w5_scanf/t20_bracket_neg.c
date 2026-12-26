// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: negated %[ sets */
#include <stdio.h>
static int eq(const char *a, const char *b) {
  int i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0) return a[i] == 0;
  return 0;
}
int main(void) {
  char s[16];
  if (sscanf("abc123", "%[^0-9]", s) != 1 || !eq(s, "abc")) return 1;
  if (sscanf("abc]", "%[^]]", s) != 1 || !eq(s, "abc")) return 2;
  if (sscanf("baa", "%[^a]", s) != 1 || !eq(s, "b")) return 3;
  if (sscanf("aaa", "%[^a]", s) != 0) return 4;
  if (sscanf("", "%[^a]", s) != EOF) return 5;
  if (sscanf("hello world", "%[^ ]", s) != 1 || !eq(s, "hello")) return 6;
  /* a negated set stops at EOF too */
  if (sscanf("xyz", "%[^0-9]", s) != 1 || !eq(s, "xyz")) return 7;
  return 0;
}
