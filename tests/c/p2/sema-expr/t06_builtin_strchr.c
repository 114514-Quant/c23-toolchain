// FEATURES: lang.gnu.builtins
// __builtin_strchr maps to the library strchr
#include <stdio.h>
int main(void) {
  const char *s = "hello, world";
  printf("%s\n", __builtin_strchr(s, 'o') + 1);
  printf("%s\n", __builtin_strchr(s, 'w'));
  if (__builtin_strchr(s, 'z') == 0)
    printf("none\n");
  return 0;
}
