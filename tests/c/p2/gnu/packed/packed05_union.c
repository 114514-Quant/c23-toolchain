// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

union __attribute__((packed)) U { char c; int i; long l; };
union V { char c; int i; };

int main(void) {
  printf("%zu %zu\n", sizeof(union U), _Alignof(union U));
  printf("%zu %zu\n", sizeof(union V), _Alignof(union V));
  return 0;
}
