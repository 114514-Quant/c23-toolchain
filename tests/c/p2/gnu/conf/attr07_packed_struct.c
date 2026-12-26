// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stddef.h>

struct __attribute__((packed)) P { char a; int b; short c; long d; };

int main(void) {
  printf("%zu\n", sizeof(struct P));
  printf("%zu\n", offsetof(struct P, a));
  printf("%zu\n", offsetof(struct P, b));
  printf("%zu\n", offsetof(struct P, c));
  printf("%zu\n", offsetof(struct P, d));
  return 0;
}
