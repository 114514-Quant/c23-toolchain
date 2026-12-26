// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: any
// A function-like invocation that spans several lines reports the line of the
// macro NAME.  The standard doesn't specify; gcc takes the macro-name line,
// clang the closing-parenthesis line; this implementation follows gcc.
#include <stdio.h>
#define W(x) (__LINE__ + (x))
#define V(a, b) \
  ((a) * 100 + (b) + __LINE__)
int main(void) {
  int v = W(
      1);
  /* the macro name W is on line 12 */
  if (v != 12 + 1) { printf("v=%d\n", v); return 1; }
  int u = V(1,
            2);
  /* the macro name V is on line 16 */
  if (u != 100 + 2 + 16) { printf("u=%d\n", u); return 2; }
  puts("func line multi ok");
  return 0;
}
