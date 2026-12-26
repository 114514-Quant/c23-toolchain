// FEATURES: lang.decl.noreturn
// ORACLE: any
// EXIT: 1
#include <stdio.h>
#include <stdlib.h>
static _Noreturn void fail(const char *msg) {
  puts(msg);
  exit(1);
}
int main(void) {
  puts("start");
  fail("boom");
  puts("unreachable");
  return 0;
}
