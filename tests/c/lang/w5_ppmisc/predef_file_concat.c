// FEATURES: pp.predef-file-line
// ORACLE: any
// C23 6.10.6: __FILE__ is a string literal, so it concatenates with another
// string literal; #line sets its value.
#include <stdio.h>
#include <string.h>
#line 40 "unit.c"
static const char *msg = "unit: " __FILE__;
int main(void) {
  if (strcmp(msg, "unit: unit.c") != 0) { puts("concat"); return 1; }
  puts("ok");
  return 0;
}
