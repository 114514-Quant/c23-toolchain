// FEATURES: lang.decl.bitfield lang.type.int-conv
// ORACLE: any
#include <stdio.h>

struct S3 { int x : 3; };
struct S5 { int x : 5; };

int main(void) {
  struct S3 a;
  struct S5 b;
  a.x = -4;          /* 3-bit signed field holds -4..3 */
  b.x = -16;         /* 5-bit signed field holds -16..15 */
  printf("%d %d\n", a.x, b.x);
  a.x = 3;
  b.x = 15;
  printf("%d %d\n", a.x, b.x);
  return 0;
}
