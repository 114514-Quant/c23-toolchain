/* bench/chaos.c — branchy integer kernel (PH2-OPT-BENCH).
 *
 * A xorshift generator drives a Collatz-style loop with data-dependent
 * branches and a mixed add/xor accumulator over ITER iterations.
 * Represents branch-heavy integer code (compilers must not hoist it away:
 * every step feeds the next).
 * Self-contained: only <stdio.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdint.h>

#define ITER 4000000u

int main(void) {
  unsigned long long rs = 0x243F6A8885A308D3ULL;
  unsigned long long acc = 0;
  for (unsigned int i = 0; i < ITER; i++) {
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    unsigned int x = (unsigned int)(rs >> 32) | 1u;
    unsigned steps = 0;
    while (x != 1u && steps < 256u) {
      x = (x & 1u) ? 3u * x + 1u : x / 2u;
      steps++;
    }
    acc += (unsigned long long)steps * (i & 1u ? 1ULL : 3ULL);
    acc ^= rs >> 7;
  }
  printf("chaos %u iterations\n", ITER);
  printf("CHECK: %llu\n", acc);
  return 0;
}
