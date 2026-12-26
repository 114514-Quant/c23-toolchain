/* bench/queens.c — N-queens counting by bitmask backtracking (PH2-OPT-BENCH).
 *
 * Counts all solutions of the 12-queens problem (14200) with the classic
 * bitmask recursion.  Pure integer work: heavy branching, function-call
 * depth and register pressure.
 * Self-contained: only <stdio.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdint.h>

#define N 12
#define REPEAT 100

static unsigned long long solutions = 0;

static void solve(unsigned full, unsigned cols, unsigned diagl, unsigned diagr) {
  if (cols == full) { solutions++; return; }
  unsigned avail = full & ~(cols | diagl | diagr);
  while (avail) {
    unsigned bit = avail & (0u - avail); /* lowest set bit */
    avail ^= bit;
    solve(full, cols | bit, (diagl | bit) << 1, (diagr | bit) >> 1);
  }
}

int main(void) {
  unsigned full = (1u << N) - 1u;
  for (int r = 0; r < REPEAT; r++)
    solve(full, 0u, 0u, 0u);
  printf("queens %d x %d\n", N, REPEAT);
  printf("CHECK: %llu\n", solutions);
  return 0;
}
