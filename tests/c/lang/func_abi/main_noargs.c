// FEATURES: lang.func.main-args lang.expr.equality
// ORACLE: any
#include <stdio.h>
int main(int argc, char **argv) {
  printf("argc=%d\n", argc);
  printf("null=%d\n", argv[argc] == 0);
  return 0;
}
