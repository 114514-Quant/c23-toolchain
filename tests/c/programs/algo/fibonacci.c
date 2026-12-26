// FEATURES: lang.prog.numeric lang.func.recursion lang.expr.arith lang.expr.bitwise
// FEATURES: lang.expr.shift lang.stmt.while lang.stmt.if lang.stmt.for lang.decl.struct
// FEATURES: lang.decl.typedef lang.expr.member lang.type.unsigned-wrap
// EXIT: 0
// ORACLE: any
/* Fibonacci three ways: naive recursion (small n), iteration, 2x2 matrix
 * exponentiation and fast doubling — all must agree.  F(93) is the largest
 * Fibonacci number that fits in 64 bits. */
#include <stdio.h>
#include <stdint.h>

typedef struct {
  uint64_t a, b, c, d;
} Mat2;

static Mat2 m2_mul(Mat2 x, Mat2 y) {
  Mat2 r;
  r.a = x.a * y.a + x.b * y.c;
  r.b = x.a * y.b + x.b * y.d;
  r.c = x.c * y.a + x.d * y.c;
  r.d = x.c * y.b + x.d * y.d;
  return r;
}

static Mat2 m2_pow(Mat2 m, unsigned int e) {
  Mat2 r = {1, 0, 0, 1};
  while (e > 0) {
    if (e & 1u) r = m2_mul(r, m);
    m = m2_mul(m, m);
    e >>= 1;
  }
  return r;
}

static uint64_t fib_iter(int n) {
  uint64_t a = 0, b = 1;
  for (int i = 0; i < n; i++) {
    uint64_t t = a + b;
    a = b;
    b = t;
  }
  return a;
}

static uint64_t fib_doubling(int n) {
  if (n == 0) return 0;
  uint64_t a = 0, b = 1; /* F(0), F(1) */
  int high = 0;
  for (int bit = 30; bit >= 0; bit--) {
    uint64_t c = a * (2 * b - a);
    uint64_t d = a * a + b * b;
    if ((n >> bit) & 1) {
      a = d;
      b = c + d;
    } else {
      a = c;
      b = d;
    }
    high = bit;
  }
  return a;
}

static int naive_calls;

static long long fib_naive(int n) {
  naive_calls++;
  if (n <= 1) return n;
  return fib_naive(n - 1) + fib_naive(n - 2);
}

int main(void) {
  Mat2 base = {1, 1, 1, 0};
  int bad = 0;
  for (int n = 0; n <= 30; n++) {
    uint64_t fi = fib_iter(n);
    uint64_t fm = m2_pow(base, (unsigned int)n).b;
    uint64_t fd = fib_doubling(n);
    if (fi != fm || fi != fd) bad++;
    if (n <= 12) printf("F(%d)=%llu\n", n, (unsigned long long)fi);
  }
  printf("F(40)=%llu\n", (unsigned long long)fib_iter(40));
  printf("F(60)=%llu\n", (unsigned long long)fib_iter(60));
  printf("F(90)=%llu\n", (unsigned long long)fib_iter(90));
  printf("F(93)=%llu\n", (unsigned long long)fib_iter(93));
  printf("F(93)_matrix=%llu F(93)_doubling=%llu\n",
         (unsigned long long)m2_pow(base, 93).b, (unsigned long long)fib_doubling(93));
  long long f20 = fib_naive(20);
  printf("F(20)_naive=%lld calls=%d agree=%d\n", f20, naive_calls, f20 == (long long)fib_iter(20));
  printf("mismatches=%d\n", bad);
  return bad == 0 && f20 == 6765 ? 0 : 1;
}
