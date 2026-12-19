// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
#include <stdio.h>
// _Thread_local with static at block scope is valid (C23 6.7.1p5).
int step(void) { static _Thread_local int x = 5; x += 2; return x; }
int main(void) {
  int a = step();
  int b = step();
  printf("%d %d\n", a, b);
  return 0;
}
