// FEATURES: lang.init.struct
// static aggregate initializer mixing int, float and string-address members
#include <stdio.h>
struct S { int a; double b; const char *s; int v[3]; };
static struct S g = { 3, 1.25, "ok", {7, 8, 9} };
static struct S z = { 0 };
int main(void) {
  if (g.a != 3 || g.b != 1.25) return 1;
  if (g.s[0] != 'o' || g.s[1] != 'k' || g.s[2] != 0) return 2;
  if (g.v[0] != 7 || g.v[1] != 8 || g.v[2] != 9) return 3;
  if (z.a != 0 || z.b != 0.0 || z.s != 0 || z.v[2] != 0) return 4;
  printf("ok\n");
  return 0;
}
