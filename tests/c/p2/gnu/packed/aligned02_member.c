// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct S { char c; int i __attribute__((aligned(16))); };

int main(void) {
  printf("%zu %zu\n", sizeof(struct S), _Alignof(struct S));
  printf("%zu %zu\n", offsetof(struct S, c), offsetof(struct S, i));
  return 0;
}
