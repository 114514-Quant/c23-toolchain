// FEATURES: lang.gnu.builtins
// __builtin_ forms and plain declarations coexist (<string.h> included)
#include <stdio.h>
#include <string.h>
int main(void) {
  char a[16], b[16];
  __builtin_memcpy(a, "builtin", 8);
  memcpy(b, "plain", 6);
  printf("%s %s\n", a, b);
  printf("%zu %zu\n", __builtin_strlen(a), strlen(b));
  printf("%d\n", __builtin_memcmp(a, b, 3) != 0);
  return 0;
}
