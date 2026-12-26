// FEATURES: pp.line pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// #line operands are macro-expanded first (C23 6.10.6p5, gcc 13):
// #line N and #line M NAME behave like the literal operands.
#include <stdio.h>
#include <string.h>
#define N 200
#define M 300
#define NAME "gen2.c"
int main(void) {
#line N
  int a = __LINE__;
#line M NAME
  int b = __LINE__;
  const char *f = __FILE__;
  if (a != 200 || b != 300) { printf("a=%d b=%d\n", a, b); return 2; }
  if (strcmp(__FILE__, "gen2.c") != 0) { printf("f=%s\n", __FILE__); return 3; }
  puts("presumed operand ok");
  return 0;
}
