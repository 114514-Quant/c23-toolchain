// FEATURES: lang.gnu.attr-aligned lang.gnu.alignof-expr
// MODE: run
// ORACLE: gcc
// `__alignof__` of an *expression* of a typedef'd aligned type uses the
// declared alignment of the object, for locals, globals and members.
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));
typedef char __attribute__((__aligned__(16))) ac16;

ai8 g;

struct S { char c; ai8 m; };

int main(void) {
  ai8 x;
  ac16 c;
  struct S s;
  printf("%zu\n", __alignof__(x));
  printf("%zu\n", __alignof__(g));
  printf("%zu\n", __alignof__(c));
  printf("%zu\n", __alignof__(s.m));
  printf("%zu\n", __alignof__(x + 0));   /* rvalue: type alignment */
  return 0;
}
