// FEATURES: lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int called;
static void bump(void) { called++; }
static void run(void (*cb)(void), int n) {
  for (int i = 0; i < n; i++)
    cb();
}
int main(void) {
  run(bump, 3);
  printf("%d\n", called);
  return 0;
}
