// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.stmt.for lang.stmt.while lang.stmt.do
// Review: loop bodies containing (inlined) calls: loop-carried state, accumulators
// and call-in-condition must survive loop-oriented passes.
#include <stdio.h>
static int state = 1;
static int next(void) { state = state * 1103515245 + 12345; return (state >> 16) & 0x7fff; }
static int acc;
static void add(int v) { acc += v; }
int main(void) {
  for (int i = 0; i < 8; i++) add(next());
  printf("%d %d\n", acc, state);
  int n = 0;
  while (next() % 4 != 0) { n++; if (n > 50) break; }
  printf("%d %d\n", n, state);
  int d = 0;
  do { d++; } while (d < 5);
  printf("%d\n", d);
  return 0;
}
