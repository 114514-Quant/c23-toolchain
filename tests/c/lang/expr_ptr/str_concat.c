// FEATURES: lang.lex.string-concat lang.expr.string-literal-obj
// MODE: run
#include <stdio.h>
int main(void) {
  const char *s = "foo" "bar";
  printf("%s\n", s);
  printf("%zu\n", sizeof("foo" "bar"));
  printf("%c\n", "ab" "cd"[2]);
  return 0;
}
