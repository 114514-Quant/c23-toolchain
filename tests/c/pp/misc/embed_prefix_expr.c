// FEATURES: pp.embed-params
// ORACLE: none
// (no oracle: gcc 13 / clang 15 predate #embed)
// C23 6.10.4.3-4: prefix/suffix pp-tokens are placed directly before/after the comma-delimited
// list of integer constants, with no comma inserted, so they can form an expression with it:
// 10 * 'A' + 1 == 651.
#include <stdio.h>
int main(void) {
  int x =
#embed "aux/emb_abc.bin" limit(1) prefix(10 *) suffix(+ 1)
  ;
  printf("%d\n", x);
  return x == 651 ? 0 : 1;
}
