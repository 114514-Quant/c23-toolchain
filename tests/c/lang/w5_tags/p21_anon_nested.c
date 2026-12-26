// FEATURES: lang.decl.anon-member lang.decl.struct lang.decl.union
// ORACLE: any
#include <stdio.h>

struct Msg {
  int type;
  union {
    struct { int a; int b; };
    struct { long wide; };
  };
};

int main(void) {
  _Static_assert(sizeof(struct Msg) == 16, "size");
  struct Msg m;
  m.type = 1;
  m.a = 10;
  m.b = 20;
  printf("%d %d %d\n", m.type, m.a, m.b);
  m.wide = 1234567890123L;
  printf("%ld\n", m.wide);
  return 0;
}
