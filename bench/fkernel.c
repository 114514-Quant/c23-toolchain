/* bench/fkernel.c — streaming floating-point kernel (PH2-OPT-BENCH).
 *
 * Repeated axpy + dot-product passes over two large double arrays: the
 * memory-bound counterpart to nbody's compute-bound loop nest.  Element
 *-wise operations only (no reassociation), so IEEE results are
 * bit-identical across compilers (harness uses -ffp-contract=off).
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define N (2u << 20)
#define PASSES 40

int main(void) {
  double *x = malloc(N * sizeof(double));
  double *y = malloc(N * sizeof(double));
  if (!x || !y) { puts("fkernel: OOM"); return 1; }
  unsigned long long rs = 0x243F6A8885A308D3ULL;
  for (unsigned int i = 0; i < N; i++) {
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    x[i] = (double)((int)(rs >> 33) % 4096) / 64.0;
    y[i] = (double)((int)(rs >> 20) % 4096) / 64.0;
  }

  double dot = 0.0;
  for (int p = 0; p < PASSES; p++) {
    double alpha = 0.5 + (double)p / (double)PASSES;
    for (unsigned int i = 0; i < N; i++)
      x[i] += alpha * y[i];
    double s = 0.0;
    for (unsigned int i = 0; i < N; i++)
      s += x[i] * y[i];
    dot += s * 1e-9; /* sequential FP adds: order fixed by the loop */
  }

  /* bit-exact checksum */
  union { double d; uint64_t u; } u;
  u.d = dot;
  unsigned long long ck = (unsigned long long)(u.u >> 1);
  printf("fkernel\n");
  printf("CHECK: %llu\n", ck);
  return 0;
}
