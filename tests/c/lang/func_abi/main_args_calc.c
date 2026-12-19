// FEATURES: lang.func.main-args lang.expr.conditional
// ARGS: 12 30
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
  if (argc != 3) return 1;
  int a = atoi(argv[1]);
  int b = atoi(argv[2]);
  printf("%d\n", a + b);
  printf("%d\n", a * b);
  printf("%s\n", a < b ? "lt" : "ge");
  return 0;
}
