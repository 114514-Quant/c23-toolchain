// FEATURES: libc.stdlib.RAND_MAX libc.stdlib_posix.rand_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
// rand_r returns values in [0, RAND_MAX] for every seed, the caller's
// seed object alone drives the sequence (reentrancy: two independent
// generators with the same seed stay in lockstep), and re-seeding the
// same value restarts the same sequence.
#include <stdlib.h>

extern int rand_r(unsigned *); /* declared by <stdlib.h> under _DEFAULT_SOURCE */

int main(void) {
  unsigned s = 42;
  for (int i = 0; i < 1000; i++) {
    int v = rand_r(&s);
    if (v < 0 || v > RAND_MAX) return 1;
  }
  unsigned a = 7, b = 7;
  for (int i = 0; i < 50; i++)
    if (rand_r(&a) != rand_r(&b)) return 2;
  unsigned s1 = 1, s2 = 1;
  if (rand_r(&s1) != rand_r(&s2)) return 3;
  /* the seed objects advanced in lockstep too */
  if (s1 != s2) return 4;
  return 0;
}
