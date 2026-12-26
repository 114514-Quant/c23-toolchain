// FEATURES: lang.expr.generic lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Generic selects an association by the type of the controlling expression
// (C11 6.5.1.1).
#include <stdio.h>
#define TN(x) _Generic((x), int: "int", long: "long", double: "double", char: "char", default: "other")
int main(void) {
  printf("%s %s %s %s\n", TN(1), TN(1L), TN(1.0), TN('c'));
  return 0;
}

