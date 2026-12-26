// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct Inner { char c; int i; };
struct __attribute__((packed)) Outer { char a; struct Inner in; short s; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct Outer), _Alignof(struct Outer));
  printf("%zu %zu %zu\n", offsetof(struct Outer, a), offsetof(struct Outer, in),
         offsetof(struct Outer, s));
  printf("%zu %zu\n", offsetof(struct Outer, in.c), offsetof(struct Outer, in.i));
  return 0;
}
