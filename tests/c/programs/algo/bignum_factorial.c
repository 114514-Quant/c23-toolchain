// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.div-mod lang.stmt.for
// FEATURES: lang.stmt.while lang.stmt.if lang.decl.array-declarator lang.init.array
// FEATURES: lang.expr.subscript lang.expr.compound-assign lang.stmt.return
// EXIT: 0
// ORACLE: any
/* Arbitrary-precision factorial: computes 50! in base-10^9 limbs and
 * prints the full decimal expansion, its length and digit sum.
 * 50! = 30414093201713378043612608166064768844377641568960512000000000000 */
#include <stdio.h>

#define LIMBS 64
#define BASE 1000000000u

static unsigned int limbs[LIMBS];
static int nlimbs;

static void mul_small(unsigned int m) {
  unsigned long long carry = 0;
  for (int i = 0; i < nlimbs; i++) {
    unsigned long long cur = (unsigned long long)limbs[i] * m + carry;
    limbs[i] = (unsigned int)(cur % BASE);
    carry = cur / BASE;
  }
  while (carry > 0) {
    limbs[nlimbs++] = (unsigned int)(carry % BASE);
    carry /= BASE;
  }
}

int main(void) {
  limbs[0] = 1;
  nlimbs = 1;
  for (int i = 2; i <= 50; i++) mul_small((unsigned int)i);

  /* print most-significant limb without padding, the rest zero-padded to 9 */
  printf("%u", limbs[nlimbs - 1]);
  for (int i = nlimbs - 2; i >= 0; i--) printf("%09u", limbs[i]);
  putchar('\n');

  /* digit count and digit sum */
  int digits = 0;
  unsigned int top = limbs[nlimbs - 1];
  while (top > 0) {
    digits++;
    top /= 10;
  }
  digits += 9 * (nlimbs - 1);
  int dsum = 0;
  for (int i = 0; i < nlimbs; i++) {
    unsigned int v = limbs[i];
    while (v > 0) {
      dsum += (int)(v % 10);
      v /= 10;
    }
  }
  /* trailing zeros of 50! = floor(50/5)+floor(50/25) */
  int tz = 50 / 5 + 50 / 25;
  printf("digits=%d dsum=%d trailing_zeros=%d\n", digits, dsum, tz);
  printf("limbs=%d base=%u\n", nlimbs, BASE);
  return 0;
}
