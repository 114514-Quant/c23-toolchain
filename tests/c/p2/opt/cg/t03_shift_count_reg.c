// t03_shift_count_reg: variable shift amounts — the x86-64 count operand must reach %cl
// while other live values keep their registers — with several distinct counts live at
// once; rotations are built from two shifts with complementary counts.
#include <stdio.h>
// FEATURES: lang.expr.shift lang.expr.bitwise lang.type.unsigned-wrap lang.opt.o2
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
static volatile unsigned g_k = 11u;
static unsigned rotl32(unsigned x, unsigned k) { return (x << k) | (x >> (32u - k)); }
static unsigned rotr32(unsigned x, unsigned k) { return (x >> k) | (x << (32u - k)); }
int main(void) {
  unsigned x = 0x12345678u, y = 0x9abcdef0u;
  unsigned k1 = g_k;         /* 11 */
  unsigned k2 = g_k + 6u;    /* 17 */
  unsigned k3 = g_k / 11u;   /* 1  */
  unsigned k4 = 32u - k1;    /* 21 */
  unsigned r1 = rotl32(x, k1) ^ rotr32(y, k2);
  unsigned r2 = rotl32(y, k3) + rotr32(x, k4);
  unsigned r3 = (x << (k1 + k3)) | (y >> (k2 - k3));
  unsigned r4 = (x >> (k4 - k3)) ^ (y << (k2 - k1));
  unsigned long xl = 0x0fedcba987654321uLL;
  unsigned long kw = (unsigned long)g_k;  /* 11 */
  unsigned long r5 = (xl << kw) ^ (xl >> (64u - kw)) ^ (xl >> (kw + 1u));
  unsigned long r6 = (xl >> kw) | (xl << (64u - kw));
  printf("%u %u %u %u %lu %lu\n", r1, r2, r3, r4, r5, r6);
  return 0;
}
