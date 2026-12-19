// FEATURES: pp.line pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// After #line, a __LINE__/__FILE__ that surfaces from a macro expansion
// reports the PRESUMED line and file of the invocation (gcc 13).
// #line 100 on physical line 10: line 11 is presumed 100, line 12 is 101.
#include <stdio.h>
#include <string.h>
#define M __LINE__
#define F __FILE__
int main(void) {
#line 100 "gen.c"
  int j = M;
  int k = __LINE__;
  const char *f = F;
  const char *d = __FILE__;
  if (j != 100 || k != 101) { printf("j=%d k=%d\n", j, k); return 2; }
  if (strcmp(f, "gen.c") != 0 || strcmp(d, "gen.c") != 0) {
    printf("f=%s d=%s\n", f, d); return 3;
  }
  puts("presumed ok");
  return 0;
}
