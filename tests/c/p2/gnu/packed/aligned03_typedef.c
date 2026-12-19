// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

typedef struct __attribute__((aligned(16))) { int i; } T;

int main(void) {
  printf("%zu %zu\n", sizeof(T), _Alignof(T));
  return 0;
}
