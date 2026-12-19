// FEATURES: lang.gnu.builtins
// __builtin_strcmp / __builtin_strncmp map to the library functions
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", __builtin_strcmp("abc", "abd") < 0,
         __builtin_strcmp("abc", "abc") == 0,
         __builtin_strcmp("b", "a") > 0);
  printf("%d %d\n", __builtin_strncmp("abcdef", "abcxyz", 3) == 0,
         __builtin_strncmp("abcdef", "abcxyz", 4) != 0);
  return 0;
}
