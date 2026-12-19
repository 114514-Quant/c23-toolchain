/* bench/sort.c — quicksort of a large array (PH2-OPT-BENCH).
 *
 * Fills 4M unsigned words from a deterministic LCG, sorts them with a
 * hand-written quicksort (median-of-three pivot, insertion sort for small
 * ranges) and verifies the order.  Exercises branches, swaps and memory
 * traffic.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define N 4000000u

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

static void sort_u32(uint32_t *a, long lo, long hi) {
  while (lo < hi) {
    if (hi - lo < 24) { /* insertion sort the tail */
      for (long i = lo + 1; i <= hi; i++) {
        uint32_t v = a[i];
        long j = i - 1;
        while (j >= lo && a[j] > v) { a[j + 1] = a[j]; j--; }
        a[j + 1] = v;
      }
      return;
    }
    long mid = lo + (hi - lo) / 2;
    /* median of three into a[lo] */
    if (a[mid] < a[lo]) { uint32_t t = a[mid]; a[mid] = a[lo]; a[lo] = t; }
    if (a[hi] < a[lo]) { uint32_t t = a[hi]; a[hi] = a[lo]; a[lo] = t; }
    if (a[hi] < a[mid]) { uint32_t t = a[hi]; a[hi] = a[mid]; a[mid] = t; }
    uint32_t pivot = a[mid];
    long i = lo, j = hi;
    while (i <= j) {
      while (a[i] < pivot) i++;
      while (a[j] > pivot) j--;
      if (i <= j) {
        uint32_t t = a[i]; a[i] = a[j]; a[j] = t;
        i++; j--;
      }
    }
    if (j - lo < hi - i) { sort_u32(a, lo, j); lo = i; }
    else { sort_u32(a, i, hi); hi = j; }
  }
}

int main(void) {
  uint32_t *a = malloc(N * sizeof(uint32_t));
  if (!a) { puts("sort: OOM"); return 1; }
  for (unsigned int i = 0; i < N; i++) a[i] = rnd();

  sort_u32(a, 0, (long)N - 1);

  unsigned long long sum = 0;
  int sorted = 1;
  for (unsigned int i = 0; i < N; i++) {
    sum += a[i];
    if (i > 0 && a[i - 1] > a[i]) sorted = 0;
  }
  printf("sort %u u32\n", N);
  printf("CHECK: %llu\n", sum + (unsigned long long)a[0] * 2ULL +
                            (unsigned long long)a[N - 1] * 3ULL +
                            (sorted ? 0ULL : 1ULL));
  free(a);
  return 0;
}
