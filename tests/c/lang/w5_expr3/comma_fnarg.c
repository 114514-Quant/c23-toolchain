// FEATURES: lang.expr.comma
/* a comma inside a function call's parentheses is the comma operator only when parenthesized */
#include <stdio.h>
static int add(int a, int b) { return a + b; }
int main(void) {
  printf("%d\n", add((1, 2), 3));
  printf("%d\n", add(1, (2, 3)));
  return 0;
}
