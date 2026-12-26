// FEATURES: lang.decl.attributes lang.decl.attr-std
// EXIT: 6
// MODE: run
// ORACLE: any
#include <stdlib.h>
[[noreturn]] void bail(int code) { exit(code); }
int main(void) {
  bail(6);
  return 0;
}
