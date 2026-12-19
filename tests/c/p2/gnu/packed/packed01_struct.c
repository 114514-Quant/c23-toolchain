// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((packed)) P { char a; int b; short c; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct P), _Alignof(struct P));
  printf("%zu %zu %zu\n", offsetof(struct P, a), offsetof(struct P, b),
         offsetof(struct P, c));
  return 0;
}
