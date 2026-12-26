// FEATURES: lang.gnu.attr-packed lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((packed, aligned(8))) S { char a; int b; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct S), _Alignof(struct S));
  printf("%zu %zu\n", offsetof(struct S, a), offsetof(struct S, b));
  return 0;
}
