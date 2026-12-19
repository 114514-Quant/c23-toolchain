// FEATURES: pp.va-args
// MODE: run
// __VA_ARGS__ forwards a fixed argument list to a function.
#include <stdio.h>
#define WRAP(...) __VA_ARGS__
#define ARGS 10, 20, 30
static int add3(int a, int b, int c) { return a + b + c; }
int main(void) {
  printf("%d\n", add3(WRAP(1, 2, 3)));
  printf("%d\n", add3(ARGS));
  return 0;
}
