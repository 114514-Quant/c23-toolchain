// FEATURES: lang.init.empty-braces
// MODE: run
// ORACLE: gcc
#include <stdio.h>
struct S { int a; int b; };
static struct S gs = {};
static int ga[5] = {};
int main(void) {
  printf("%d %d %d\n", gs.a, gs.b, ga[4]);
  return 0;
}
