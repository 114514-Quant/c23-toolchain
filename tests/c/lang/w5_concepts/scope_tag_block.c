// FEATURES: lang.decl.tag-scope
// MODE: run
// 6.2.1p4 + 6.7.2.3 - a tag declared in a block is scoped to that block;
// sibling blocks may declare distinct tags with the same name
#include <stddef.h>
int main(void) {
  size_t a = 0, b = 0;
  {
    struct tag { int x; } t;
    t.x = 1;
    a = sizeof(struct tag);
  }
  {
    struct tag { long x; } t;
    t.x = 2;
    b = sizeof(struct tag);
  }
  return (a == 4 && b == 8) ? 0 : 1;
}
