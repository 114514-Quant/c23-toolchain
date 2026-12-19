// FEATURES: lang.gnu.builtins
// ORACLE: any
#include <stdio.h>
int main(void) {
#if __has_builtin(__builtin_expect)
  printf("builtin expect\n");
#else
  printf("no builtin\n");
#endif
#if __has_builtin(__nosuchbuiltin)
  printf("bad\n");
#else
  printf("builtin unknown absent\n");
#endif
  return 0;
}
