// FEATURES: pp.line
// ORACLE: any
// C23 6.10.6: #line digit-sequence "s-char-sequence" sets line and file name.
#include <stdio.h>
#include <string.h>
int main(void) {
#line 200 "renamed.c"
  if (__LINE__ != 200) { puts("line"); return 1; }
  if (strcmp(__FILE__, "renamed.c") != 0) { puts("file"); return 2; }
  puts("ok");
  return 0;
}
