// p3/bitint_abi/xi_w127_neg_rev: c23cc-compiled callee, clang-compiled caller.
// Reverse of xi_w127_neg: c23cc returns _BitInt(127) -1 — the padding above
// bit 126 must be handed over zeroed (the boundary-canonical form), not
// sign-extended across the whole container — and receives -1 as an argument.
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w127_neg_rev.s
// FEATURES: lang.type.bitint lang.func.prototype-conv
#include <stdio.h>
typedef _BitInt(127) I;
I neg(void) { return -1; }
int takes(I x) { return x == -1; }
extern void w127_neg_rev_run(void);
int a, b;
int main(void) {
  w127_neg_rev_run();
  printf("%d %d\n", a, b);
  return (!a) + 2 * (!b);
}
