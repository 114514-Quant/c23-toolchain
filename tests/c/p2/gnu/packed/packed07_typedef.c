// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

typedef struct __attribute__((packed)) { char a; int b; short c; } T;
typedef struct { char a; int b; } U;

int main(void) {
  printf("%zu %zu\n", sizeof(T), _Alignof(T));
  printf("%zu %zu\n", offsetof(T, a), offsetof(T, b));
  printf("%zu %zu\n", sizeof(U), _Alignof(U));
  return 0;
}
