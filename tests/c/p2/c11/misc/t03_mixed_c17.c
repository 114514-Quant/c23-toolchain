// FEATURES: lang.std.c17-mode lang.prog.real-c11
// CFLAGS: -std=c17
// ORACLE: any
// C17 keeps the C11 semantics: non-prototype declarations, auto as a
// storage class, _Static_assert, anonymous unions.
#include <stdio.h>
int twice();
int main(void) {
  auto int x = twice(21);
  _Static_assert(sizeof(int) == 4, "int is 4 bytes");
  struct { int tag; union { int n; }; } v;
  v.tag = 1;
  v.n = 42;
  printf("%d %d\n", x, v.n);
  return 0;
}
int twice(int a) { return 2 * a; }

