// FEATURES: lang.decl.static-assert
// C23 6.7.12: offsetof-style member offsets are integer constant expressions.
// ORACLE: any
#include <stddef.h>
#include <stdio.h>
struct S { int a; int b; };
_Static_assert(offsetof(struct S, a) == 0, "first member");
_Static_assert(offsetof(struct S, b) == sizeof(int), "second member");
int main(void) {
  printf("%d\n", (int)offsetof(struct S, b));
  return 0;
}
