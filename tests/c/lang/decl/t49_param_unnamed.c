// FEATURES: lang.decl.unnamed-params
// ORACLE: clang
#include <stdio.h>
static int first(int a, int) { return a; }
static int second(int, int b) { return b; }
static void nop(int, int) { }
int main(void) {
  nop(1, 2);
  printf("%d %d\n", first(11, 22), second(11, 22));
  return 0;
}
