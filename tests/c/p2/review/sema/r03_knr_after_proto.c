// FEATURES: lang.std.knr-def lang.type.compat lang.func.prototype-conv
// MODE: run
// CFLAGS: -std=c11
// A prototype declaration followed by a K&R definition of the same function is
// compatible when the promoted parameter types match (C11 6.7.6.3p15); the call
// converts its argument to the prototyped parameter type.
#include <stdio.h>
int add(int, int);
int add(a, b) int a; int b; { return a + b; }
int main(void) {
  printf("%d\n", add(20, 22));
  return 0;
}
