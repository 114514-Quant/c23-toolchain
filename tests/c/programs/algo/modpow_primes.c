// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.bitwise lang.expr.shift
// FEATURES: lang.expr.relational lang.expr.logical lang.stmt.while lang.stmt.for
// FEATURES: lang.stmt.if lang.type.unsigned-wrap lang.expr.cast lang.expr.subscript
// EXIT: 0
// ORACLE: any
/* Modular exponentiation (square-and-multiply) and a deterministic
 * Miller-Rabin test (bases 2,3,5,7 — exact for n < 3215031751).
 * Counts primes in [10^9, 10^9+1000] and exposes the Carmichael number
 * 561, which fools the Fermat test but not Miller-Rabin. */
#include <stdio.h>
#include <stdint.h>

static uint64_t modpow(uint64_t base, uint64_t exp, uint64_t mod) {
  uint64_t result = 1 % mod;
  base %= mod;
  while (exp > 0) {
    if (exp & 1u) result = result * base % mod;
    base = base * base % mod;
    exp >>= 1;
  }
  return result;
}

static uint64_t mulmod(uint64_t a, uint64_t b, uint64_t m) {
  return a * b % m; /* safe: m < 2^32 */
}

static int is_prime_mr(uint32_t n) {
  if (n < 2) return 0;
  if (n % 2 == 0) return n == 2;
  if (n % 3 == 0) return n == 3;
  uint32_t bases[] = {2, 3, 5, 7};
  for (int bi = 0; bi < 4; bi++) {
    uint32_t a = bases[bi];
    if (a >= n) continue;
    uint32_t d = n - 1;
    int r = 0;
    while ((d & 1u) == 0) {
      d >>= 1;
      r++;
    }
    uint64_t x = modpow(a, d, n);
    if (x == 1 || x == n - 1) continue;
    int pass = 0;
    for (int i = 0; i < r - 1; i++) {
      x = mulmod(x, x, n);
      if (x == n - 1) {
        pass = 1;
        break;
      }
    }
    if (!pass) return 0;
  }
  return 1;
}

static int is_prime_trial(uint32_t n) {
  if (n < 2) return 0;
  for (uint32_t d = 2; (uint64_t)d * d <= n; d++)
    if (n % d == 0) return 0;
  return 1;
}

int main(void) {
  /* sanity: modpow against repeated multiplication */
  int mp_ok = 1;
  for (uint32_t m = 2; m < 40; m++) {
    for (uint32_t b = 0; b < 8; b++) {
      uint64_t acc = 1;
      for (int e = 0; e < 12; e++) {
        if (modpow(b, e, m) != acc) mp_ok = 0;
        acc = acc * b % m;
      }
    }
  }
  printf("modpow_ok=%d\n", mp_ok);
  printf("2^10 mod 1000=%llu 3^100 mod 101=%llu\n",
         (unsigned long long)modpow(2, 10, 1000), (unsigned long long)modpow(3, 100, 101));

  /* Miller-Rabin must agree with trial division on [2, 5000] */
  int agree = 1;
  int npr = 0;
  for (uint32_t n = 0; n <= 5000; n++) {
    if (is_prime_mr(n) != is_prime_trial(n)) agree = 0;
    if (is_prime_mr(n)) npr++;
  }
  printf("mr_agrees=%d primes_to_5000=%d\n", agree, npr);

  /* primes in [10^9, 10^9+1000] */
  int found = 0;
  uint32_t firsts[8];
  for (uint32_t n = 1000000000u; n <= 1000001000u; n++)
    if (is_prime_mr(n)) {
      if (found < 8) firsts[found] = n;
      found++;
    }
  printf("primes_in_range=%d first:", found);
  for (int i = 0; i < 8 && i < found; i++) printf(" %u", firsts[i]);
  putchar('\n');

  /* Carmichael number 561 = 3 * 11 * 17 */
  int fermat_fooled = (modpow(2, 560, 561) == 1);
  printf("fermat_561_fooled=%d miller_561_prime=%d\n", fermat_fooled, is_prime_mr(561));
  return mp_ok && agree ? 0 : 1;
}
