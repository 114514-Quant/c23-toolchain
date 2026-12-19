// FEATURES: lang.expr.string-literal-obj lang.expr.pointer-arith
// MODE: run
#include <stdio.h>
int main(void) {
  const char *s = "pointers";
  const char *t = s + 4;
  printf("%s\n", t);
  printf("%c\n", *(s + 6));
  printf("%s\n", &s[2]);
  printf("%d\n", s[8]);
  return 0;
}
