// FEATURES: lang.prog.numeric lang.func.recursion lang.expr.arith lang.expr.bitwise
// FEATURES: lang.expr.shift lang.expr.relational lang.expr.equality lang.stmt.if
// FEATURES: lang.stmt.while lang.stmt.for lang.expr.conditional lang.init.array
// EXIT: 0
// ORACLE: any
/* Euclid's GCD (iterative and recursive), extended Euclid with Bezout
 * coefficients, LCM, binary (Stein) GCD and modular inverses.
 * Every identity is verified before it is printed. */
#include <stdio.h>

static int gcd_iter(int a, int b) {
  while (b != 0) {
    int t = a % b;
    a = b;
    b = t;
  }
  return a;
}

static int gcd_rec(int a, int b) { return b == 0 ? a : gcd_rec(b, a % b); }

static int ext_gcd(int a, int b, int *x, int *y) {
  if (b == 0) {
    *x = 1;
    *y = 0;
    return a;
  }
  int x1, y1;
  int g = ext_gcd(b, a % b, &x1, &y1);
  *x = y1;
  *y = x1 - (a / b) * y1;
  return g;
}

static long long lcm(int a, int b) { return (long long)(a / gcd_iter(a, b)) * b; }

static int binary_gcd(int a, int b) {
  if (a == 0) return b;
  if (b == 0) return a;
  int shift = 0;
  while (((a | b) & 1) == 0) {
    a >>= 1;
    b >>= 1;
    shift++;
  }
  while ((a & 1) == 0) a >>= 1;
  do {
    while ((b & 1) == 0) b >>= 1;
    if (a > b) { int t = a; a = b; b = t; }
    b -= a;
  } while (b != 0);
  return a << shift;
}

int main(void) {
  int pairs[][2] = {{1071, 462}, {462, 1071}, {17, 5}, {270, 192}, {10007, 7},
                    {1, 1}, {0, 9}, {9, 0}, {123456, 7890}, {65537, 65535}};
  int ok = 1;
  for (int i = 0; i < 10; i++) {
    int a = pairs[i][0], b = pairs[i][1];
    int g1 = gcd_iter(a, b), g2 = gcd_rec(a, b), g3 = binary_gcd(a, b);
    int x, y;
    int g4 = ext_gcd(a, b, &x, &y);
    long long bez = (long long)a * x + (long long)b * y;
    if (g1 != g2 || g1 != g3 || g1 != g4 || bez != g1) ok = 0;
    printf("gcd(%d,%d)=%d lcm=%lld bezout=%d*%d+%d*%d=%lld\n",
           a, b, g1, lcm(a, b), a, x, b, y, bez);
  }
  /* modular inverses modulo the prime 97 */
  int inv_ok = 1;
  for (int a = 1; a < 97; a++) {
    int x, y;
    int g = ext_gcd(a, 97, &x, &y);
    int inv = ((x % 97) + 97) % 97;
    if (g != 1 || (long long)a * inv % 97 != 1) inv_ok = 0;
    if (a <= 8) printf("inv(%d) mod 97 = %d\n", a, inv);
  }
  printf("bezout_ok=%d inverses_ok=%d\n", ok, inv_ok);
  return ok && inv_ok ? 0 : 1;
}
