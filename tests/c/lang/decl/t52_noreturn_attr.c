// FEATURES: lang.decl.noreturn
// ORACLE: clang
#include <stdio.h>
#include <stdlib.h>
[[noreturn]] static void bye(int code) { exit(code); }
int main(void) {
  printf("bye\n");
  bye(0);
  return 0;
}
