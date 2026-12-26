// FEATURES: lang.std.knr-def lang.func.recursion lang.prog.real-c11
// CFLAGS: -std=c11
// ORACLE: any
// Fibonacci through an old-style recursive definition.
#include <stdio.h>
long fib();
int main(void) {
  printf("%ld\n", fib(10));
  return 0;
}
long fib(n) long n; { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

