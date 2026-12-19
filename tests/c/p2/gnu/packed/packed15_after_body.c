// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct B { char a; int b; } __attribute__((packed));

int main(void) {
  printf("%zu %zu\n", sizeof(struct B), _Alignof(struct B));
  printf("%zu %zu\n", offsetof(struct B, a), offsetof(struct B, b));
  return 0;
}
