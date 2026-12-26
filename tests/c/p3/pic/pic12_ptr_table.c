// FEATURES: lang.link.init-array lang.decl.func-ptr
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
static int neg(int x) { return -x; }
static int sq(int x) { return x * x; }
static int id(int x) { return x; }
int (*tab[3])(int) = { neg, sq, id };
int main(void) {
  int acc = 0;
  for (int i = 0; i < 3; i++) acc += tab[i](i + 2);
  printf("%d\n", acc);
  return 0;
}
