/* bench/sieve.c — Sieve of Eratosthenes (PH2-OPT-BENCH).
 *
 * Counts the primes below LIMIT, REPS times over a byte array.  Exercises
 * byte stores, a strided inner loop and branch-poor control flow.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>" (prime count and prime sum, wrapped).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define LIMIT 30000000u
#define REPS 2

int main(void) {
  unsigned char *flags = malloc((size_t)LIMIT + 1);
  if (!flags) { puts("sieve: OOM"); return 1; }

  unsigned long long count = 0, sum = 0;
  for (int rep = 0; rep < REPS; rep++) {
    memset(flags, 1, (size_t)LIMIT + 1);
    flags[0] = flags[1] = 0;
    for (unsigned int i = 2; i * i <= LIMIT; i++)
      if (flags[i])
        for (unsigned int j = i * i; j <= LIMIT; j += i)
          flags[j] = 0;
    count = 0; sum = 0;
    for (unsigned int i = 2; i <= LIMIT; i++)
      if (flags[i]) { count++; sum += i; }
  }

  printf("sieve below %u\n", LIMIT);
  printf("CHECK: %llu\n", count * 1000003ULL + (sum & 0xFFFFFFFFULL));
  free(flags);
  return 0;
}
