// FEATURES: lang.expr.string-literal-obj lang.expr.subscript
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%c %c\n", "hello"[1], 1["hello"]);
  printf("%c\n", "hello"[4]);
  const char *p = "0123456789";
  printf("%d\n", p[9] - p[0]);
  return 0;
}
