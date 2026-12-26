// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// __LINE__ from a macro body takes the line of the OUTERMOST invocation.
#include <stdio.h>
#define WHERE() __LINE__
#define HERE __LINE__
int main(void) {
  int a = WHERE();
  int b = HERE;
  int c = WHERE() + WHERE();
  if (a != 9 || b != 10 || c != 2 * 11) { printf("a=%d b=%d c=%d\n", a, b, c); return 1; }
  puts("macro line ok");
  return 0;
}
