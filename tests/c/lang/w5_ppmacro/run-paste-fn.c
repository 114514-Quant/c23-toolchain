// FEATURES: pp.paste
// MODE: run
// EXIT: 0
// Token pasting builds the names of functions that are then called.
#include <stdio.h>
#define CAT(a, b) a##b
static int fn_one(void) { return 1; }
static int fn_two(void) { return 22; }
int main(void) {
  printf("%d %d\n", CAT(fn_, one)(), CAT(fn_, two)());
  return 0;
}
