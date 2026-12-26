// FEATURES: lang.init.static-address lang.expr.string-literal-obj
// String literals as address constants
#include <stdio.h>
#include <string.h>
static const char *s1 = "hello";
static const char *s2 = &"hello"[1];
static const char *s3 = "hello" + 4;
int main(void) {
  printf("%s %s %c\n", s1, s2, *s3);
  printf("%d %d\n", (int)(s2 - s1), strcmp(s1, "hello") == 0);
  return 0;
}
