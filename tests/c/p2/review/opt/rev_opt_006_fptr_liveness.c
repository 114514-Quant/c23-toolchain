// CFLAGS: -O2
// ORACLE: any
// FEATURES: lang.opt.o2 lang.opt.inline lang.decl.func-ptr lang.decl.storage-static
// MODE: run
// Review: PH2-OPT-INLINE / module pruning. A static function whose address is taken
// (global initializer, local array of pointers, indirect call) must stay live and
// behave, while still being inlinable at its direct call sites.
#include <stdio.h>
static int addk(int a, int b) { return a + b; }
static int mulk(int a, int b) { return a * b; }
static int subk(int a, int b) { return a - b; }
static int (*const ops[3])(int, int) = {addk, mulk, subk};
static int apply(int (*f)(int, int), int a, int b) { return f(a, b); }
static int fold(int x) { return addk(x, 1); }   /* direct call, inlinable */
int main(void) {
  int acc = 0;
  for (int i = 0; i < 3; i++) acc += ops[i](10, i + 1);
  printf("%d\n", acc);
  printf("%d %d\n", apply(ops[0], 3, 4), apply(ops[2], 3, 4));
  int (*local)(int, int) = mulk;
  printf("%d\n", local(6, 7));
  printf("%d %d\n", fold(5), addk(5, 1));
  return 0;
}
