// cp03: priorities across translation units. Prioritised constructors from
// every TU run ascending by priority regardless of which TU they come from
// (101 in aux A, 150 in aux B); unprioritised constructors run last in link
// order of the input objects (A before B).
// FEATURES: lang.decl.linkage-multi-tu lang.gnu.attr-ctor lang.link.init-array
// MODE: run
// FILES: aux/cp_a.c aux/cp_b.c
#include <stdio.h>
int main(void) { puts("main"); return 0; }
