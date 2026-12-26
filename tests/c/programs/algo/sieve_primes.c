// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.logical lang.expr.bitwise
// FEATURES: lang.stmt.for lang.stmt.if lang.expr.subscript lang.decl.array-declarator
// FEATURES: lang.init.array lang.type.bool lang.expr.compound-assign lang.decl.static-local
// EXIT: 0
// ORACLE: any
/* Sieve of Eratosthenes up to 100000: counts primes, reports selected
 * primes, twin-prime pairs, the largest prime gap, and verifies Goldbach's
 * conjecture (every even number in [4, 2000] is the sum of two primes). */
#include <stdio.h>
#include <stdbool.h>

#define LIMIT 100000

static bool composite[LIMIT + 1];
static int primes[10000];

int main(void) {
  int count = 0;
  for (int i = 2; i <= LIMIT; i++) {
    if (!composite[i]) {
      primes[count++] = i;
      for (long long j = (long long)i * i; j <= LIMIT; j += i)
        composite[j] = true;
    }
  }
  int twins = 0;
  for (int i = 0; i + 1 < count; i++)
    if (primes[i] + 2 == primes[i + 1]) twins++;

  long long sum_below_100 = 0;
  for (int i = 0; primes[i] < 100; i++) sum_below_100 += primes[i];

  /* largest gap between consecutive primes below LIMIT */
  int gap = 0, gap_at = 0;
  for (int i = 0; i + 1 < count; i++)
    if (primes[i + 1] - primes[i] > gap) {
      gap = primes[i + 1] - primes[i];
      gap_at = primes[i];
    }

  /* Goldbach: every even number in [4, 2000] is p + q with both prime */
  int goldbach_ok = 1, goldbach_fail_at = 0;
  for (int n = 4; n <= 2000; n += 2) {
    int found = 0;
    for (int i = 0; primes[i] * 2 <= n; i++)
      if (!composite[n - primes[i]]) {
        found = 1;
        break;
      }
    if (!found) {
      goldbach_ok = 0;
      goldbach_fail_at = n;
      break;
    }
  }

  printf("count=%d\n", count);
  printf("first=%d tenth=%d hundredth=%d thousandth=%d last=%d\n",
         primes[0], primes[9], primes[99], primes[999], primes[count - 1]);
  printf("twins=%d\n", twins);
  printf("sum_below_100=%lld\n", sum_below_100);
  printf("is_prime_99991=%d is_prime_99995=%d\n", !composite[99991], !composite[99995]);
  printf("largest_gap=%d after=%d\n", gap, gap_at);
  printf("goldbach_ok=%d fail_at=%d\n", goldbach_ok, goldbach_fail_at);
  return goldbach_ok ? 0 : 1;
}
