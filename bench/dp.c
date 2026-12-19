/* bench/dp.c — longest common subsequence (PH2-OPT-BENCH).
 *
 * LCS of two generated strings with two rolling uint16 rows: a dense
 * O(N*M) dynamic-programming grid with data-dependent branches.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define NA 6144u
#define NB 6144u
#define PAIRS 8

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned char rnd_char(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned char)('a' + (rs >> 33) % 26u);
}

int main(void) {
  uint16_t *prev = malloc((NB + 1u) * sizeof(uint16_t));
  uint16_t *cur = malloc((NB + 1u) * sizeof(uint16_t));
  unsigned char *a = malloc(NA);
  unsigned char *b = malloc(NB);
  if (!prev || !cur || !a || !b) { puts("dp: OOM"); return 1; }

  unsigned long long ck = 0;
  for (int p = 0; p < PAIRS; p++) {
    for (unsigned int i = 0; i < NA; i++) a[i] = rnd_char();
    for (unsigned int i = 0; i < NB; i++) b[i] = rnd_char();
    for (unsigned int j = 0; j <= NB; j++) prev[j] = 0;
    for (unsigned int i = 1; i <= NA; i++) {
      cur[0] = 0;
      for (unsigned int j = 1; j <= NB; j++) {
        if (a[i - 1] == b[j - 1])
          cur[j] = (uint16_t)(prev[j - 1] + 1);
        else
          cur[j] = prev[j] > cur[j - 1] ? prev[j] : cur[j - 1];
      }
      uint16_t *t = prev; prev = cur; cur = t;
    }
    ck = ck * 1000003ULL + prev[NB];
  }

  printf("LCS %ux%u x %d pairs\n", NA, NB, PAIRS);
  printf("CHECK: %llu\n", ck);
  free(prev); free(cur); free(a); free(b);
  return 0;
}
