// FEATURES: pp.line pp.predef-file-line
// MODE: run
// ORACLE: any
// C23 6.10.10.1: __LINE__ inside a function-like macro replacement list is
// evaluated at the point of the INVOCATION, not at the #define line.  Before
// the fix this reported the definition-site line (the assert.h bug).
#include <stdio.h>
#define WHERE() __LINE__
int main(void) {
  int a = WHERE();
  if (a != 10) { printf("a=%d\n", a); return 1; }
  int b = WHERE();
  if (b != 12) { printf("b=%d\n", b); return 2; }
  /* two invocations on one line both report that line */
  int c = WHERE() + WHERE();
  if (c != 2 * 15) { printf("c=%d\n", c); return 3; }
  puts("func line ok");
  return 0;
}
