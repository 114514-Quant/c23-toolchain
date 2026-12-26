// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// `cleanup(f)` runs `f(&var)` when a block-scope variable leaves scope at the
// end of its block, including the end of a function body.
#include <stdio.h>

static int log_[8], n;
static void note(int *p) { log_[n++] = *p; }
static void f2(void) { int x __attribute__((cleanup(note))) = 7; }

int main(void) {
  {
    int y __attribute__((cleanup(note))) = 1;
  }
  log_[n++] = 50;             /* y is already cleaned here */
  f2();
  log_[n++] = 60;             /* x is already cleaned here */
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
