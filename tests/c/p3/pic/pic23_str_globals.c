// FEATURES: lang.init.string-array lang.expr.string-literal-obj
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
const char *msg = "hello pic";
char buf[8] = "abc";
int main(void) {
  buf[0] = 'A';
  printf("%s %s %d\n", msg, buf, buf[3] == 0);
  return 0;
}
