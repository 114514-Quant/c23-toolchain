// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
#include <stddef.h>
struct S { char a; int b; long c; };
int main(void) {
  printf("%zu\n", __builtin_offsetof(struct S, a));
  printf("%zu\n", __builtin_offsetof(struct S, b));
  printf("%zu\n", __builtin_offsetof(struct S, c));
  printf("%d\n", __builtin_offsetof(struct S, b) == offsetof(struct S, b));
  return 0;
}
