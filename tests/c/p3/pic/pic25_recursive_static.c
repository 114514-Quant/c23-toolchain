// FEATURES: lang.func.recursion
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
static long fact(int n) { return n <= 1 ? 1 : n * fact(n - 1); }
static long fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
int main(void) {
  printf("%ld %ld\n", fact(6), fib(15));
  return 0;
}
