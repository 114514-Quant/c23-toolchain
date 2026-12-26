// self_wdirty: dirty padding bits - values whose bits above N-1 are not the
// canonical sign extension, built by union punning.  Comparisons, arithmetic
// and shifts must look at bits 0..N-1 only; the padding is unspecified.
// ORACLE: none
// (the padding layout after a store is implementation-defined)
// FEATURES: lang.type.bitint lang.expr.arith lang.expr.shift
#include <stdio.h>
typedef _BitInt(65) b65;
typedef _BitInt(100) b100;
int main(void) {
  int ok = 1;
  /* b65: value bits 0..64 (bit 64 = sign), padding bits 65..127 */
  union { unsigned long l[2]; b65 v; } d0a, d0b, dm1a, dm1b;
  d0a.l[0] = 0; d0a.l[1] = 2;                    /* value 0, bit 65 dirty */
  d0b.l[0] = 0; d0b.l[1] = 0xFFFFFFFFFFFFFFFEUL; /* value 0, padding all 1 */
  dm1a.l[0] = 0UL - 1; dm1a.l[1] = 1;            /* -1, padding 0 */
  dm1b.l[0] = 0UL - 1; dm1b.l[1] = 0UL - 1;      /* -1, padding all 1 */
  ok &= d0a.v == 0 && d0b.v == 0 && d0a.v == d0b.v && d0a.v < 1;
  ok &= d0a.v + 1 == 1 && (d0b.v >> 1) == 0 && (d0b.v >> 64) == 0;
  ok &= dm1a.v == -1 && dm1b.v == -1 && dm1a.v == dm1b.v;
  ok &= dm1a.v < 0 && dm1b.v < 0 && dm1a.v + 1 == 0 && dm1b.v + 1 == 0;
  ok &= (dm1a.v >> 1) == -1 && (dm1b.v >> 1) == -1 && (dm1b.v >> 64) == -1;
  ok &= dm1a.v / 100 == 0 && dm1b.v * 3 == -3 && d0a.v * 3 == 0;
  /* b100: value bits 0..99 (limb1 bits 0..35), padding limb1 bits 36..63 */
  union { unsigned long l[2]; b100 v; } e0, em1a, em1b;
  e0.l[0] = 0; e0.l[1] = 0xFFFFFFF000000000UL;   /* value 0, padding all 1 */
  em1a.l[0] = 0UL - 1; em1a.l[1] = 0xFFFFFFFFFUL;   /* -1, padding 0 */
  em1b.l[0] = 0UL - 1; em1b.l[1] = 0UL - 1;         /* -1, padding all 1 */
  ok &= e0.v == 0 && e0.v == (b100)0 && e0.v < 1 && e0.v + 1 == 1;
  ok &= (e0.v >> 99) == 0 && e0.v * 3 == 0;
  ok &= em1a.v == -1 && em1b.v == -1 && em1a.v == em1b.v && em1a.v < 0;
  ok &= em1a.v + 1 == 0 && em1b.v + 1 == 0;
  ok &= (em1a.v >> 1) == -1 && (em1b.v >> 99) == -1 && em1b.v / 100 == 0;
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
