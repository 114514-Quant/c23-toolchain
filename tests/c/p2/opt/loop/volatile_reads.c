// p2/opt/loop/volatile_reads: each read of a volatile object is its own access:
// two reads must not be merged into one even when nothing else in between
// could change the value, and a volatile read inside a loop runs per iteration.
// FEATURES: lang.opt.o2 lang.opt.loop lang.opt.ssa
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static volatile int vv = 1;
static int plain = 1;

static void setv(int x) { vv = x; }

int main(void) {
  int a = vv; /* read 1 */
  setv(7);
  int b = vv; /* read 2: must see 7 */
  setv(-3);
  int c = vv; /* read 3: must see -3 */
  int p1 = plain;
  plain = 9;
  int p2 = plain; /* non-volatile: sequence points still order these */
  printf("%d %d %d %d %d\n", a, b, c, p1, p2);
  int s = 0;
  for (int i = 0; i < 3; i++) {
    s += vv; /* one volatile read per iteration */
    setv(i + 10);
  }
  printf("%d %d\n", s, vv);
  return 0;
}
