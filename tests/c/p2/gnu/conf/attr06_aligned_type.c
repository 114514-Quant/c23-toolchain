// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((aligned(32))) S32 { char c; };
struct A { char c; int i __attribute__((aligned(8))); };
struct B { char c; } __attribute__((aligned(16)));

int main(void) {
  printf("%zu %zu\n", sizeof(struct S32), (unsigned long)__alignof__(struct S32));
  printf("%zu %zu\n", sizeof(struct A), (unsigned long)__alignof__(struct A));
  printf("%zu %zu\n", sizeof(struct B), (unsigned long)__alignof__(struct B));
  return 0;
}
