// FEATURES: lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct S1 { char c; int i; char d; };
struct S2 { char c; char d; int i; };
struct S3 { char c; short s; char d; };

int main(void) {
  _Static_assert(sizeof(struct S1) == 12, "S1");
  _Static_assert(sizeof(struct S2) == 8, "S2");
  _Static_assert(sizeof(struct S3) == 6, "S3");
  _Static_assert(offsetof(struct S1, i) == 4, "S1.i");
  _Static_assert(offsetof(struct S3, d) == 4, "S3.d");
  printf("%d %d %d\n", (int)sizeof(struct S1), (int)sizeof(struct S2), (int)sizeof(struct S3));
  return 0;
}
