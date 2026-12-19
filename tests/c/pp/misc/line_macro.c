// FEATURES: pp.line
// ORACLE: any
#include <stdio.h>
/* #line operands are macro-expanded before use */
#define L 300
#define F "renamed.c"
int main(void) {
#line L
  int b = __LINE__;
#line L F
  int c = __LINE__;
  const char *s = __FILE__;
  printf("%d %d %s\n", b, c, s);
  return 0;
}
