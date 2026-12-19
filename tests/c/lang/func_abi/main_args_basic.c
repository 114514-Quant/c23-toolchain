// FEATURES: lang.func.main-args lang.expr.subscript
// ARGS: alpha beta gamma
// ORACLE: any
#include <stdio.h>
int main(int argc, char **argv) {
  printf("argc=%d\n", argc);
  printf("argv1=%s\n", argv[1]);
  printf("argv3=%s\n", argv[3]);
  printf("c1=%c\n", argv[2][0]);
  return 0;
}
