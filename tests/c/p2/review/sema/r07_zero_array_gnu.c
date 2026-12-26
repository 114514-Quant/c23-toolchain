// FEATURES: lang.gnu.typeof lang.decl.array-declarator
// MODE: run
// ORACLE: any
// Zero-length arrays are a GNU extension GCC accepts in GNU modes: sizeof == 0 and
// a zero-length leading member does not shift the following member (GCC struct layout).
#include <stdio.h>
#include <stddef.h>
struct S { int a[0]; int b; };
int main(void) {
  int x[0];
  printf("%d %d\n", (int)sizeof(x), (int)offsetof(struct S, b));
  return 0;
}
