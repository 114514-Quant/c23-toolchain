// FEATURES: lang.init.union
#include <stdio.h>
union U { int i; unsigned char c[4]; };
union V { int i; struct { unsigned char a, b; } s; };
int main(void) {
  union U u = {42};
  union U v = {.c = {1, 2}};
  union V w = {.s = {7, 8}};
  printf("%d %d %d\n", u.i, u.c[0], u.c[1]);
  printf("%d %d %d\n", v.c[0], v.c[1], v.c[2]);
  printf("%d %d\n", w.s.a, w.s.b);
  return 0;
}
