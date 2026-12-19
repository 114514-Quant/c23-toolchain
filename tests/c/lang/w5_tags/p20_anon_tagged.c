// FEATURES: lang.decl.anon-member lang.decl.union lang.expr.member
// ORACLE: any
#include <stdio.h>

struct Shape {
  int kind;                 /* 0 = rect, 1 = circle */
  union {
    struct { int w, h; } rect;
    struct { int r; } circle;
  };
};

int main(void) {
  struct Shape s;
  s.kind = 1;
  s.circle.r = 5;
  printf("%d %d\n", s.kind, s.circle.r);
  s.kind = 0;
  s.rect.w = 3;
  s.rect.h = 4;
  printf("%d %d %d\n", s.kind, s.rect.w, s.rect.h);
  return 0;
}
