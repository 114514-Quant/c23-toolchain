// p2/strdedup/many: many literals across three TUs; duplicates merge, unique
// literals stay distinct, and every reference reads the right bytes.
// FEATURES: lang.link.sections lang.expr.string-literal-obj lang.decl.linkage-multi-tu
// FILES: aux/strdup_many_a.c aux/strdup_many_b.c
// ORACLE: none
// (cross-TU merging is unspecified, C23 6.4.5p7; c23cc always merges, gcc only with -fmerge-constants = -O1+)
#include <stdio.h>
#include <string.h>
const char *a_alpha(void);  // "alpha"   (also in b)
const char *a_beta(void);   // "beta"    (also in b)
const char *a_gamma(void);  // "gamma"   (unique to a)
const char *b_alpha(void);  // "alpha"
const char *b_beta(void);   // "beta"
const char *b_long(void);   // "beta long"
int main(void) {
  if (a_alpha() != b_alpha()) return 1;    // cross-TU duplicate merges
  if (a_beta() != b_beta()) return 2;      // cross-TU duplicate merges
  if (a_alpha() == a_beta()) return 3;     // distinct texts stay distinct
  if (a_alpha() == a_gamma()) return 4;
  if (a_beta() == b_long()) return 5;      // "beta" is not tail-merged into
                                           // "beta long" unless the linker
                                           // chooses to; both must stay correct
  if (strcmp(a_gamma(), "gamma") != 0) return 6;
  if (strcmp(b_long(), "beta long") != 0) return 7;
  if (memcmp(a_alpha(), "alpha\0", 6) != 0) return 8;
  if (memcmp(a_beta(), "beta\0", 5) != 0) return 9;
  if (a_alpha()[5] != 0 || b_long()[9] != 0) return 10;
  return 0;
}
