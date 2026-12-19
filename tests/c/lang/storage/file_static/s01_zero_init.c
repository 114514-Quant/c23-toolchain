// FEATURES: lang.decl.storage-static lang.init.zero-fill
// File-scope objects with static storage duration are zero-initialized.
#include <stdio.h>
int zi;
char zc;
long zl;
unsigned zu;
int za[4];
struct S { int a; char b; long c; } zs;
int *zp;
int main(void) {
  printf("%d %d %ld %u\n", zi, zc, zl, zu);
  printf("%d %d %d %d\n", za[0], za[1], za[2], za[3]);
  printf("%d %d %ld\n", zs.a, zs.b, zs.a + zs.c);
  printf("%d\n", zp == 0);
  return 0;
}
