// FEATURES: lang.expr.generic lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Types not named in any association select the default branch; _Generic
// does not perform integer promotions (short stays short).
#include <stdio.h>
#define TN(x) _Generic((x), int: "int", long: "long", double: "double", char: "char", default: "other")
int main(void) {
  printf("%s %s\n", TN(1.0f), TN((short)1));
  return 0;
}

