// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: any
// __LINE__ written directly in a macro ARGUMENT is a direct use at the call
// site: it reports the line of the argument token itself, whether it is
// substituted verbatim, stringized, or rescanned.
#include <stdio.h>
#define TAKE(x) (x)
#define TWICE(x) ((x) + (x))
int main(void) {
  int a = TAKE(__LINE__);
  if (a != 11) { printf("a=%d\n", a); return 1; }
  int b = TWICE(__LINE__);
  if (b != 2 * 13) { printf("b=%d\n", b); return 2; }
  /* argument spanning lines: the token sits on line 17 */
  int c = TAKE(
      __LINE__);
  if (c != 17) { printf("c=%d\n", c); return 3; }
  puts("func arg line ok");
  return 0;
}
