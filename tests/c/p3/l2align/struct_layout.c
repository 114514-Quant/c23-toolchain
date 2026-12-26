// FEATURES: lang.gnu.attr-aligned lang.expr.sizeof
// MODE: run
// ORACLE: gcc
// A struct member of a typedef'd aligned type aligns the member and the struct:
// offsets, sizeof and struct alignment all follow the member's 8-byte alignment.
#include <stdio.h>
#include <stddef.h>

typedef int myint __attribute__((aligned(8)));
typedef char __attribute__((__aligned__(16))) mychar;

struct S { char c; myint m; };
struct T { char c; mychar m; };
struct U { myint a; char b; };

int main(void) {
  printf("%zu\n", sizeof(struct S));
  printf("%zu\n", offsetof(struct S, m));
  printf("%zu\n", _Alignof(struct S));
  printf("%zu\n", sizeof(struct T));
  printf("%zu\n", offsetof(struct T, m));
  printf("%zu\n", _Alignof(struct T));
  printf("%zu\n", sizeof(struct U));
  printf("%zu\n", _Alignof(struct U));
  return 0;
}
