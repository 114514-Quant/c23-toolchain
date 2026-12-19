// FEATURES: lang.decl.anon-member lang.decl.struct lang.decl.union lang.expr.member
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Node {
  int kind;
  union {
    int i;
    char c;
  };
};

int main(void) {
  _Static_assert(sizeof(struct Node) == 8, "node");
  _Static_assert(offsetof(struct Node, i) == 4, "i");
  _Static_assert(offsetof(struct Node, c) == 4, "c");
  struct Node n;
  n.kind = 0;
  n.i = 42; /* anonymous union member accessed directly */
  printf("%d %d\n", n.kind, n.i);
  n.c = 'x';
  printf("%d %c\n", n.kind, n.c);
  return 0;
}
