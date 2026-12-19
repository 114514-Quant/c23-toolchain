// FEATURES: lang.init.static-address lang.decl.struct
// Address constants: struct members and 2D arrays
#include <stdio.h>
struct S { int x; int y; };
static struct S s = {1, 2};
static int *px = &s.x;
static int *py = &s.y;
static int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
static int *q1 = &m[1][2];
static int *q2 = m[1];
static int *q3 = *m + 4;
int main(void) {
  printf("%d %d %d %d %d\n", *px, *py, *q1, *q2, *q3);
  printf("%d\n", (int)(q1 - &m[0][0]));
  return 0;
}
