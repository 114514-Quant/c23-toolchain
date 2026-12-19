// CFLAGS: -O2
// ORACLE: any
// FEATURES: lang.opt.o2 lang.opt.ssa lang.stmt.for lang.expr.assign
// MODE: run
// Review: dead-store elimination must only remove stores that cannot be observed:
// stores through pointers into globals, volatile objects and callee-visible state stay.
#include <stdio.h>
int gsum;
int garr[4];
static void accum(int v) { gsum += v; }
static void fill(int i, int v) { garr[i] = v; }
int main(void) {
  int dead = 1;          /* dead local store: removable */
  dead = dead + 1;
  int live = 0;
  for (int i = 0; i < 4; i++) { live += i; fill(i, i * i); }
  accum(live);
  accum(10);
  int *p = &gsum;
  *p += 100;             /* store through pointer: observable */
  int unused_loop = 0;
  for (int i = 0; i < 3; i++) { accum(i); unused_loop += 7; }  /* accum stays */
  printf("%d %d %d %d\n", gsum, garr[0], garr[2], garr[3]);
  return 0;
}
