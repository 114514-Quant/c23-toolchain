// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((packed)) In { char c; int i; };
struct Out { char a; struct In in; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct Out), _Alignof(struct Out));
  printf("%zu %zu\n", offsetof(struct Out, a), offsetof(struct Out, in));
  printf("%zu %zu\n", offsetof(struct Out, in.c), offsetof(struct Out, in.i));
  return 0;
}
