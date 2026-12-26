// FEATURES: lang.gnu.attr-packed lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct S { char c; int x __attribute__((packed, aligned(2))); };

int main(void) {
  printf("%zu %zu\n", sizeof(struct S), _Alignof(struct S));
  printf("%zu %zu\n", offsetof(struct S, c), offsetof(struct S, x));
  return 0;
}
