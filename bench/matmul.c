/* bench/matmul.c — dense integer matrix multiplication (PH2-OPT-BENCH).
 *
 * Classic O(N^3) triple loop over int matrices with an int64 accumulator,
 * repeated REPS times.  The i-k-j order keeps the inner loop cache friendly
 * and gives the optimiser a clean reduction to work on.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>" (sum of all result elements, wrapped).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define N 512
#define REPS 4

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

int main(void) {
  size_t n = N;
  int32_t *a = malloc(n * n * sizeof(int32_t));
  int32_t *b = malloc(n * n * sizeof(int32_t));
  int64_t *c = malloc(n * n * sizeof(int64_t));
  if (!a || !b || !c) { puts("matmul: OOM"); return 1; }

  for (size_t i = 0; i < n * n; i++) {
    a[i] = (int32_t)(rnd() % 64u);
    b[i] = (int32_t)(rnd() % 64u);
  }

  unsigned long long ck = 0;
  for (int rep = 0; rep < REPS; rep++) {
    for (size_t i = 0; i < n * n; i++) c[i] = 0;
    for (size_t i = 0; i < n; i++) {
      for (size_t k = 0; k < n; k++) {
        int64_t aik = a[i * n + k];
        int64_t *crow = c + i * n;
        const int32_t *brow = b + k * n;
        for (size_t j = 0; j < n; j++)
          crow[j] += aik * brow[j];
      }
    }
    /* wrap-around sum: deterministic, no UB (all unsigned) */
    for (size_t i = 0; i < n * n; i++)
      ck = ck * 0x100000001B3ULL + (unsigned long long)c[i];
  }

  printf("matmul %dx%d x%d\n", N, N, REPS);
  printf("CHECK: %llu\n", ck);
  free(a); free(b); free(c);
  return 0;
}
