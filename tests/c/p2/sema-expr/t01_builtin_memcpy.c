// FEATURES: lang.gnu.builtins
// __builtin_memcpy maps to the library memcpy (no <string.h> included)
#include <stdio.h>
int main(void) {
  char s[8] = "????????";
  __builtin_memcpy(s, "abc", 4);
  printf("%s\n", s);
  int a[4] = {1, 2, 3, 4}, b[4];
  __builtin_memcpy(b, a, sizeof a);
  printf("%d %d %d %d\n", b[0], b[1], b[2], b[3]);
  return 0;
}
