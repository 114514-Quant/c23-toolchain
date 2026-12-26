/* bench/nbody.c — floating-point kernel (PH2-OPT-BENCH).
 *
 * N-body style pairwise force accumulation over B bodies for STEPS time
 * steps, all doubles, no libm: multiply/add only, so every compiler that
 * evaluates IEEE-754 operations in program order produces bit-identical
 * results (the benchmark harness compiles host compilers with
 * -ffp-contract=off).  Exercises FP arithmetic, loop nests and memory.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define B 512
#define STEPS 160

static double x[B], y[B], z[B], vx[B], vy[B], vz[B];

int main(void) {
  unsigned long long rs = 0x243F6A8885A308D3ULL;
  for (int i = 0; i < B; i++) {
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    x[i] = (double)(int)(rs >> 33) / 1024.0;
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    y[i] = (double)(int)(rs >> 33) / 1024.0;
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    z[i] = (double)(int)(rs >> 33) / 1024.0;
  }

  double energy = 0.0;
  for (int s = 0; s < STEPS; s++) {
    for (int i = 0; i < B; i++) {
      double ax = 0.0, ay = 0.0, az = 0.0;
      for (int j = 0; j < B; j++) {
        if (j == i) continue;
        double dx = x[j] - x[i], dy = y[j] - y[i], dz = z[j] - z[i];
        double d2 = dx * dx + dy * dy + dz * dz + 0.25; /* softening */
        double inv = 1.0 / (d2 * d2 * d2);              /* no sqrt */
        inv = inv * (dx + dy + dz);                     /* keep it live */
        ax += dx * inv;
        ay += dy * inv;
        az += dz * inv;
      }
      vx[i] += ax * 0.001;
      vy[i] += ay * 0.001;
      vz[i] += az * 0.001;
    }
    for (int i = 0; i < B; i++) {
      x[i] += vx[i] * 0.001;
      y[i] += vy[i] * 0.001;
      z[i] += vz[i] * 0.001;
    }
    energy += x[0] * 0.5 + y[s % B] * 0.25 + z[(s * 7) % B] * 0.125;
  }

  /* bit-exact checksum of a few accumulators (IEEE-754, no contraction) */
  union { double d; uint64_t u; } ux, uy, uz;
  ux.d = energy; uy.d = x[0]; uz.d = z[B - 1];
  uint64_t ck = (ux.u >> 1) ^ (uy.u >> 3) ^ (uz.u >> 5);
  printf("nbody\n");
  printf("CHECK: %llu\n", (unsigned long long)ck);
  return 0;
}
