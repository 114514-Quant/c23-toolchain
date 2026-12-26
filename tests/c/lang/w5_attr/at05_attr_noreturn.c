// FEATURES: lang.decl.noreturn
// MODE: run
// C23 6.7.13: [[noreturn]] on a function that does not return to its caller.
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>
[[noreturn]] void finish(int code) {
  printf("finishing %d\n", code);
  exit(code);
}
int main(void) {
  finish(0);
}
