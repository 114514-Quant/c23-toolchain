/* bench/fib.c — big-integer Fibonacci (PH2-OPT-BENCH).
 *
 * Computes F(100000) with 32-bit limbs in base 2^32 (addition only),
 * accumulating a checksum over the result limbs.  Exercises carry chains,
 * long dependency chains and array traffic.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>" (limb count of F(N) and wrapped limb sum).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define NFIB 200000u

int main(void) {
  /* F(NFIB) has about 0.694*NFIB bits; 2^32 limbs => ~NFIB/4.6 limbs. */
  size_t cap = (size_t)(NFIB / 4u) + 16u;
  uint32_t *a = calloc(cap, sizeof(uint32_t)); /* F(i-1) */
  uint32_t *b = calloc(cap, sizeof(uint32_t)); /* F(i)   */
  if (!a || !b) { puts("bignum: OOM"); return 1; }
  size_t la = 1, lb = 1;
  a[0] = 0; b[0] = 1;

  unsigned long long limb_sum = 0, top_limb = 0, top_limbs = 0;
  for (unsigned int i = 2; i <= NFIB; i++) {
    size_t n = lb > la ? lb : la;
    for (size_t j = la; j < n; j++) a[j] = 0; /* zero-extend the shorter */
    uint64_t carry = 0;
    for (size_t j = 0; j < n; j++) {
      uint64_t s = (uint64_t)a[j] + b[j] + carry;
      a[j] = (uint32_t)s;
      carry = s >> 32;
    }
    if (carry) { a[n] = (uint32_t)carry; n++; }
    /* a = F(i) with n limbs, b = F(i-1) with lb limbs; swap them */
    uint32_t *t = a; a = b; b = t;
    la = lb;
    lb = n;
    if (i == NFIB) {
      top_limbs = lb;
      for (size_t j = 0; j < lb; j++) limb_sum += b[j];
      top_limb = b[lb - 1];
    }
  }

  printf("bignum F(%u): %llu limbs\n", NFIB, top_limbs);
  printf("CHECK: %llu\n", limb_sum + top_limb * 3ULL + top_limbs);
  free(a); free(b);
  return 0;
}
