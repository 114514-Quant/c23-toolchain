// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// `return` evaluates the return expression FIRST, then runs the cleanups:
// the cleanup here adds 7 to g, and the returned value must not see it.
#include <stdio.h>
int log_[8], n, g;
void note(int *p) { log_[n++] = *p; g += 7; }
int getg(void) { return g; }
int f(void) {
  int a __attribute__((cleanup(note))) = 5;
  return getg();              /* 0, not 7 */
}
int main(void) {
  int r = f();
  printf("%d %d %d\n", r, g, log_[0]);
  return 0;
}
