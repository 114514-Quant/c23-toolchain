// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct A { int i; int x __attribute__((packed)); };
struct B { char c; int x __attribute__((packed)); };
struct C { char c; short s __attribute__((packed)); int i; };

int main(void) {
  printf("%zu %zu %zu\n", sizeof(struct A), offsetof(struct A, i),
         offsetof(struct A, x));
  printf("%zu %zu %zu\n", sizeof(struct B), offsetof(struct B, c),
         offsetof(struct B, x));
  printf("%zu %zu %zu %zu\n", sizeof(struct C), offsetof(struct C, s),
         offsetof(struct C, i), _Alignof(struct C));
  return 0;
}
