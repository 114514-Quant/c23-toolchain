// FEATURES: lang.decl.bitfield lang.type.bool
// ORACLE: any
#include <stdio.h>
#include <stdbool.h>

struct B { bool flag : 1; bool ok : 1; };

int main(void) {
  _Static_assert(sizeof(struct B) == 1, "size");
  struct B b = { 0 };
  b.flag = true;
  b.ok = 3;      /* any nonzero value converts to true */
  printf("%d %d %d\n", b.flag, b.ok, (int)sizeof(struct B));
  b.flag = 0;
  printf("%d\n", b.flag);
  return 0;
}
