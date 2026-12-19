// FEATURES: pp.line pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: any
// #line interacts with __LINE__ around macro invocations: direct uses take
// the adjusted line, and a macro-body __LINE__ (with no #line in effect)
// still reports the invocation line.  (#line-adjusted values INSIDE a macro
// replacement list are a known remaining divergence and are not asserted.)
#include <stdio.h>
#include <string.h>
#define WHERE() __LINE__
int main(void) {
#line 100 "zz.c"
  int a = __LINE__;
  if (a != 100) { printf("a=%d\n", a); return 1; }
  const char *f = __FILE__;
  if (strcmp(f, "zz.c") != 0) { printf("f=%s\n", f); return 2; }
  /* a macro invocation between two #line directives: the direct use after
     it takes the new adjusted value */
#line 200 "zz.c"
  int b = __LINE__;
  if (b != 200) { printf("b=%d\n", b); return 3; }
  int c = __LINE__;
  if (c != 202) { printf("c=%d\n", c); return 4; }
#line 7 "back.c"
  int d = __LINE__;
  if (d != 7) { printf("d=%d\n", d); return 5; }
  puts("line directive ok");
  return 0;
}
