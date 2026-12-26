// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

typedef int myint __attribute__((aligned(8)));
typedef char __attribute__((__aligned__(16))) mychar;

struct S { char c; myint m; };

int main(void) {
  printf("%zu\n", __alignof__(myint));
  printf("%zu\n", __alignof__(mychar));
  printf("%zu\n", sizeof(struct S));
  return 0;
}
