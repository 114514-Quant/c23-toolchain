// FEATURES: lang.expr.string-literal-obj
// identical string literals denote one object; distinct literals do not
#include <stdio.h>
int main(void) {
  printf("%d\n", "hello" == "hello");
  printf("%d\n", "hello" == "hellp");
  const char *a = "same";
  const char *b = "same";
  printf("%d\n", a == b);
  return 0;
}
