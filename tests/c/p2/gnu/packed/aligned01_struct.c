// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((aligned(32))) S { int i; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct S), _Alignof(struct S));
  printf("%zu\n", __alignof__(struct S));
  return 0;
}
