// p3/bitint_abi/xi_w127_neg: c23cc caller -> clang-compiled callee.  Negative
// _BitInt(127) values across the call boundary: the callee returns -1 (clang
// zero-fills the padding above bit 126; the caller's comparison must accept
// that form) and receives -1 as an argument (the caller must hand over the
// boundary-canonical form, not a full-container sign extension, because the
// foreign callee compares whole limbs including the padding).
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w127_neg.s
// FEATURES: lang.type.bitint lang.func.prototype-conv
#include <stdio.h>
typedef _BitInt(127) I;
extern I neg(void);
extern int takes(I x);
int main(void) {
  int a = neg() == (I)-1;
  int b = takes((I)-1);
  printf("%d %d\n", a, b);
  return (!a) + 2 * (!b);
}
