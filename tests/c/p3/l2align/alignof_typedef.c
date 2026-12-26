// FEATURES: lang.gnu.attr-aligned lang.gnu.alignof-expr
// MODE: run
// ORACLE: gcc
// __alignof__/__alignof__ of typedef'd aligned types: the typedef's
// __attribute__((aligned(N))) raises the alignment of the type; the argument
// may be a general constant expression (`aligned(1 << 3)`).
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));
typedef char __attribute__((__aligned__(16))) ac16;
typedef long al __attribute__((aligned));
typedef int sh8 __attribute__((aligned(1 << 3)));

int main(void) {
  printf("%zu\n", __alignof__(ai8));
  printf("%zu\n", __alignof__(ac16));
  printf("%zu\n", __alignof__(al));
  printf("%zu\n", __alignof__(int));
  printf("%zu\n", __alignof__(char));
  printf("%zu\n", __alignof__(sh8));
  printf("%d\n", __alignof__(ai8) == _Alignof(ai8));
  printf("%d\n", _Alignof(int) == 4);
  return 0;
}
