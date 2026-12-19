// p2/strdedup/cross_tu: identical literals in different translation units
// are merged by the linker into one object; references from both TUs must
// point at the merged copy and read the same bytes.
// FEATURES: lang.expr.string-literal-obj lang.decl.linkage-multi-tu lang.link.sections
// FILES: aux/strdup_a.c aux/strdup_b.c
// ORACLE: none
// (cross-TU merging is unspecified, C23 6.4.5p7; c23cc always merges, gcc only with -fmerge-constants = -O1+)
#include <stdio.h>
const char *from_a(void);   // returns "cross-tu shared literal" defined in aux
const char *from_b(void);   // returns the same literal text in another TU
int main(void) {
  const char *pa = from_a();
  const char *pb = from_b();
  if (pa != pb) {
    fprintf(stderr, "cross-TU literals not merged: %p != %p\n", (void *)pa, (void *)pb);
    return 1;
  }
  if (pa[0] != 'c' || pa[8] != ' ' || pa[23] != '\0') return 2;
  if (pb[9] != 's' || pb[12] != 'r') return 3;
  return 0;
}
