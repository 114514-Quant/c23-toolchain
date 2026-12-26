// FEATURES: lang.gnu.builtins
// __builtin_strlen maps to the library strlen
#include <stdio.h>
int main(void) {
  printf("%zu\n", __builtin_strlen("hello"));
  char s[10] = "ab";
  s[0] = 'x';
  printf("%zu\n", __builtin_strlen(s));
  printf("%zu\n", __builtin_strlen(""));
  return 0;
}
