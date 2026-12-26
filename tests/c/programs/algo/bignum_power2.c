// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.div-mod lang.stmt.while
// FEATURES: lang.stmt.for lang.decl.array-declarator lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.type.unsigned-wrap
// EXIT: 0
// ORACLE: any
/* Big-integer powers of two: computes 2^1000 in decimal (base 10^9 limbs),
 * prints digit count, digit sum, first/last digits and the exact value of
 * 2^128.  Known: 2^1000 has 302 digits and digit sum 1366. */
#include <stdio.h>

#define MAXL 64
#define BASE 1000000000u

static unsigned int limbs[MAXL];
static int nlimbs;

static void double_limbs(void) {
  unsigned int carry = 0;
  for (int i = 0; i < nlimbs; i++) {
    unsigned int v = limbs[i] * 2u + carry;
    limbs[i] = v % BASE;
    carry = v / BASE;
  }
  if (carry > 0) limbs[nlimbs++] = carry;
}

int main(void) {
  limbs[0] = 1;
  nlimbs = 1;
  for (int i = 0; i < 1000; i++) double_limbs();

  int digits = 9 * (nlimbs - 1);
  for (unsigned int t = limbs[nlimbs - 1]; t > 0; t /= 10) digits++;
  int dsum = 0;
  for (int i = 0; i < nlimbs; i++)
    for (unsigned int v = limbs[i]; v > 0; v /= 10) dsum += (int)(v % 10);
  printf("digits=%d dsum=%d limbs=%d\n", digits, dsum, nlimbs);

  /* first 12 and last 12 digits of 2^1000 */
  unsigned long long head = limbs[nlimbs - 1];
  int hd = 0;
  for (unsigned long long t = head; t > 0; t /= 10) hd++;
  printf("head=%llu headdigits=%d\n", head, hd);
  printf("tail=%09u%09u\n", limbs[1], limbs[0]);

  /* 2^128 exactly: 340282366920938463463374607431768211456 */
  unsigned int p128[8];
  int n128 = 1;
  p128[0] = 1;
  for (int i = 0; i < 128; i++) {
    unsigned int carry = 0;
    for (int j = 0; j < n128; j++) {
      unsigned int v = p128[j] * 2u + carry;
      p128[j] = v % BASE;
      carry = v / BASE;
    }
    if (carry > 0) p128[n128++] = carry;
  }
  printf("2^128=%u", p128[n128 - 1]);
  for (int i = n128 - 2; i >= 0; i--) printf("%09u", p128[i]);
  putchar('\n');
  return 0;
}
