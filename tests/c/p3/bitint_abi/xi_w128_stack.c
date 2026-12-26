// p3/bitint_abi/xi_w128_stack: c23cc caller -> clang-compiled callee.  Five int
// arguments leave one GP register; the 16-byte _BitInt(128) falls back to the
// stack while the trailing int takes the register.  The clang side also receives
// a dirty-padding _BitInt(100) (bits above N-1 not the canonical sign extension)
// built by the c23cc caller; its comparison must look at bits 0..N-1 only.
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w128_stack.s
// FEATURES: lang.type.bitint lang.func.many-args
#include <stdio.h>
typedef unsigned _BitInt(128) u128;
typedef _BitInt(128) b128;
typedef _BitInt(100) b100;
extern void w128stack_f(int, int, int, int, int, b128, int);
extern int w128dirty0(b100);
extern int w128dirtym1(b100);
int seen_args, seen_lo, seen_hi, seen_last;   /* defined here, extern in aux */

int main(void) {
  u128 wu = (u128)0x123456789abcdef0UL | ((u128)0x0fedcba987654321UL << 64);
  w128stack_f(11, 22, 33, 44, 55, (b128)wu, 66);
  /* value 0 with dirty padding: bits 100..127 are ones, canonical would be 0 */
  union { b100 v; unsigned long pat[2]; } z;
  z.pat[0] = 0;
  z.pat[1] = 0xFFFFFFF000000000UL;   /* global bits 100..127 = 1 */
  /* value -1 with dirty padding: bits 100..127 are zero, canonical would be 1 */
  union { b100 v; unsigned long pat[2]; } m;
  m.pat[0] = 0UL - 1;
  m.pat[1] = 0xFFFFFFFFFUL;          /* global bits 64..99 = 1, 100..127 = 0 */
  int ok = seen_args && seen_lo && seen_hi && seen_last;
  ok &= w128dirty0(z.v) == 1 && w128dirty0((b100)0) == 1 && w128dirty0((b100)5) == 0;
  ok &= w128dirtym1(m.v) == 1 && w128dirtym1((b100)-1) == 1 && w128dirtym1((b100)5) == 0;
  printf("%d %d %d %d %d\n", seen_args, seen_lo, seen_hi, seen_last, ok);
  return ok ? 0 : 1;
}
