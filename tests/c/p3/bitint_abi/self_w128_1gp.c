// self_w128_1gp: five int arguments leave ONE GP register (r9); the 16-byte
// _BitInt(128) needs two consecutive GP registers, so the WHOLE argument falls
// back to the stack (all-or-nothing, psABI 3.2.3 step 5) while the trailing int
// still takes the last register.  Low limb, high limb and the trailing int are
// all distinct nonzero values, so a mis-placed limb or a swapped stack/register
// read cannot cancel out.
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.many-args
#include <stdio.h>
typedef _BitInt(128) b128;
typedef unsigned _BitInt(128) u128;
static int ok_lo, ok_hi, ok_last, ok_args;
static void f(int a1, int a2, int a3, int a4, int a5, b128 w, int last) {
  u128 u = (u128)w;                       /* all 128 bits, padding-free */
  unsigned long lo = (unsigned long)u;
  unsigned long hi = (unsigned long)(u >> 64);
  ok_args = a1 == 11 && a2 == 22 && a3 == 33 && a4 == 44 && a5 == 55;
  ok_lo = lo == 0x123456789abcdef0UL;
  ok_hi = hi == 0x0fedcba987654321UL;
  ok_last = last == 66;
}
int main(void) {
  u128 wu = (u128)0x123456789abcdef0UL | ((u128)0x0fedcba987654321UL << 64);
  f(11, 22, 33, 44, 55, (b128)wu, 66);
  printf("ok=%d\n", ok_args && ok_lo && ok_hi && ok_last);
  return ok_args && ok_lo && ok_hi && ok_last ? 0 : 1;
}
