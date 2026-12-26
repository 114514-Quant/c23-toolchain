// FEATURES: pp.predef-std
// ORACLE: none
// C23 6.10.10.1: the __STDC_EMBED_* macros take the values 0, 1 and 2
// (c23cc supports #embed, docs/DESIGN.md section 2).
#include <stdio.h>
int main(void) {
  if (__STDC_EMBED_NOT_FOUND__ != 0) { puts("nf"); return 1; }
  if (__STDC_EMBED_FOUND__ != 1) { puts("f"); return 2; }
  if (__STDC_EMBED_EMPTY__ != 2) { puts("e"); return 3; }
  puts("ok");
  return 0;
}
