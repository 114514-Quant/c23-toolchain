// FEATURES: pp.predef-std
// ORACLE: none
// c23cc target values (docs/DESIGN.md §2, C23/PP/Types.lean): C23, hosted,
// LP64 x86_64 Linux, threads and atomics supported (phase 2), UTF-16/32, embed status macros.
// (__STDC_NO_COMPLEX__ is checked by tests/c/p3/complex, task PH2-P3-COMPLEX.)
#include <stdio.h>
int main(void) {
  if (__STDC_VERSION__ != 202311L) { puts("version"); return 1; }
  if (__STDC_HOSTED__ != 1) { puts("hosted"); return 2; }
#ifdef __STDC_NO_THREADS__
  puts("threads");
  return 3;
#endif
#ifdef __STDC_NO_ATOMICS__
  puts("atomics");
  return 4;
#endif
  if (__STDC_UTF_16__ != 1 || __STDC_UTF_32__ != 1) { puts("utf"); return 6; }
  if (__x86_64__ != 1 || __linux__ != 1 || __LP64__ != 1) { puts("target"); return 7; }
  if (__CHAR_BIT__ != 8 || __SIZEOF_LONG__ != 8 || __SIZEOF_POINTER__ != 8) { puts("sizes"); return 8; }
  if (__STDC_EMBED_NOT_FOUND__ != 0 || __STDC_EMBED_FOUND__ != 1 || __STDC_EMBED_EMPTY__ != 2) { puts("embed"); return 9; }
  if (__c23cc__ != 1) { puts("c23cc"); return 10; }
  puts("exact ok");
  return 0;
}
