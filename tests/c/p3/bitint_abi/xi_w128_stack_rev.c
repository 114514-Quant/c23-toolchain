// p3/bitint_abi/xi_w128_stack_rev: c23cc-compiled callee, clang-compiled caller.
// Reverse of xi_w128_stack: the clang side builds the distinct low/high limb
// values and dirty-padding _BitInt(100) values and drives c23cc callees; five
// ints leave one GP register, so the 16-byte _BitInt(128) goes to the stack
// while the trailing int takes the register.
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w128_stack_rev.s
// FEATURES: lang.type.bitint lang.func.many-args
#include <stdio.h>
typedef unsigned _BitInt(128) u128;
typedef _BitInt(128) b128;
typedef _BitInt(100) b100;
int seen_args, seen_lo, seen_hi, seen_last, dirty_ok;
void w128stack_f(int a1, int a2, int a3, int a4, int a5, b128 w, int last) {
  u128 u = (u128)w;
  seen_args = a1 == 11 && a2 == 22 && a3 == 33 && a4 == 44 && a5 == 55;
  seen_lo = (unsigned long)u == 0x123456789abcdef0UL;
  seen_hi = (unsigned long)(u >> 64) == 0x0fedcba987654321UL;
  seen_last = last == 66;
}
int w128dirty0(b100 v) { return v == 0; }
int w128dirtym1(b100 v) { return v == (b100)-1; }
extern void w128stack_rev_run(void);
int main(void) {
  w128stack_rev_run();
  int ok = seen_args && seen_lo && seen_hi && seen_last && dirty_ok == 0x3f;
  printf("%d %d %d %d %x %d\n", seen_args, seen_lo, seen_hi, seen_last,
         dirty_ok, ok);
  return ok ? 0 : 1;
}
