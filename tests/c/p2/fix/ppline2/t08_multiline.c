// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// Macro invocations spanning physical lines: __LINE__ from the macro
// body reports the line of the macro NAME token; __LINE__ passed as a
// macro argument reports the line where the argument token is written
// (gcc 13).
#include <stdio.h>
#define W(v) v = __LINE__
#define TAKE(a, b) a = b
int main(void) {
  int v;
  W(
    v);
  int u;
  TAKE(
    u,
    __LINE__);
  if (v != 13 || u != 18) { printf("v=%d u=%d\n", v, u); return 2; }
  puts("multiline ok");
  return 0;
}
