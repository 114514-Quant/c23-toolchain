// FEATURES: pp.line
// ORACLE: any
// C23 6.10.6: the pp-tokens after #line are macro-expanded before use.
#define L 300
#define F "expanded.c"
#include <stdio.h>
#include <string.h>
int main(void) {
#line L F
  if (__LINE__ != 300) { puts("line"); return 1; }
  if (strcmp(__FILE__, "expanded.c") != 0) { puts("file"); return 2; }
  puts("ok");
  return 0;
}
