// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((packed)) Inner { char x; int y; };
struct __attribute__((packed)) Outer { char a; struct Inner in; int b; };
struct __attribute__((packed)) Arr { char c; short arr[3]; };

int main(void) {
  printf("%zu\n", sizeof(struct Inner));
  printf("%zu\n", offsetof(struct Outer, a));
  printf("%zu\n", offsetof(struct Outer, in));
  printf("%zu\n", offsetof(struct Outer, b));
  printf("%zu\n", sizeof(struct Outer));
  printf("%zu\n", offsetof(struct Arr, arr));
  printf("%zu\n", sizeof(struct Arr));
  return 0;
}
