// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

static int fact(int n) {
  if (n <= 1) return 1;
  return n * fact(n - 1);
}

static int fib(int n) {
  if (n < 2) return n;
  return fib(n - 1) + fib(n - 2);
}

int main(void) {
  printf("%d %d\n", fact(6), fib(10));
  return 0;
}
