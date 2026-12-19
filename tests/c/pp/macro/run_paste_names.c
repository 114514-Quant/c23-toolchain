// FEATURES: pp.paste pp.func-macro
// MODE: run
#include <stdio.h>
#define CAT3(a, b, c) a ## b ## c
#define CALL(f) f(7)
int f1(int x) { return x + 1; }
int f2(int x) { return x + 2; }
int main(void) {
  printf("%d %d\n", CALL(CAT3(f, 1, )), CALL(CAT3(f, 2, )));
  return 0;
}
