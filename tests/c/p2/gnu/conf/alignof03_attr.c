// FEATURES: lang.gnu.alignof-expr lang.gnu.attr-aligned
// MODE: run
#include <stdio.h>

struct __attribute__((aligned(16))) A16 { char c; };
typedef int ai8 __attribute__((aligned(8)));

int main(void) {
  printf("%zu\n", __alignof__(struct A16));
  printf("%zu\n", __alignof__(ai8));
  printf("%zu\n", __alignof__(char));
  return 0;
}
