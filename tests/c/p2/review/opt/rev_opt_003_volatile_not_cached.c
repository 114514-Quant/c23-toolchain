// CFLAGS: -O2
// ORACLE: any
// FEATURES: lang.opt.o2 lang.opt.ssa lang.type.qualifiers
// MODE: run
// Review: PH2-OPT-SSA / PH2-OPT-LOOP-GVN contract. Volatile objects are read and
// written exactly as written: no caching of a volatile load across a call, no
// elision of a volatile store, no reordering visible through the counter.
#include <stdio.h>
volatile int vin;
volatile int vout;
int seq;
static int step(int v) { seq++; vout = v; return v; }
int main(void) {
  vin = 1;
  int a = vin + vin;            /* two separate volatile reads */
  int b = step(vin) + vin;      /* read, call, read again */
  vout = a;
  int c = vin;
  vin = 42;
  int d = c + vin;              /* read before the write must see the old value */
  printf("%d %d %d %d %d\n", a, b, c, d, seq);
  printf("%d %d\n", vout, vin);
  return 0;
}
