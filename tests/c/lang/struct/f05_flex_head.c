// FEATURES: lang.decl.flex-array lang.decl.struct lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Head { char t; short len; char payload[]; };

int main(void) {
  _Static_assert(sizeof(struct Head) == 4, "head");
  _Static_assert(offsetof(struct Head, len) == 2, "len");
  _Static_assert(offsetof(struct Head, payload) == 4, "payload");
  /* array of structs with a flexible array member: sizeof is the fixed part */
  struct Head hs[3];
  printf("%d %d\n", (int)sizeof hs, (int)(sizeof hs / sizeof hs[0]));
  return 0;
}
