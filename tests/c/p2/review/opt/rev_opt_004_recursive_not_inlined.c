// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.func.recursion lang.stmt.if
// Review: self-recursive and mutually recursive static functions must keep working
// when the inliner runs (they are not inlining candidates, and their bodies must
// survive the pipeline unchanged).
#include <stdio.h>
static int odd(int n);
static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static int odd(int n) { return n == 0 ? 0 : even(n - 1); }
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static int depth(int n) { if (n <= 0) return 0; return 1 + depth(n - 1); }
int main(void) {
  printf("%d %d %d\n", even(10), odd(10), even(7));
  printf("%d\n", fib(15));
  printf("%d\n", depth(100));
  return 0;
}
