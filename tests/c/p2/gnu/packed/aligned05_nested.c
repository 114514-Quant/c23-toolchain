// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((aligned(16))) A { char c; };
struct B { char x; struct A a; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct A), _Alignof(struct A));
  printf("%zu %zu\n", sizeof(struct B), _Alignof(struct B));
  printf("%zu %zu\n", offsetof(struct B, x), offsetof(struct B, a));
  return 0;
}
