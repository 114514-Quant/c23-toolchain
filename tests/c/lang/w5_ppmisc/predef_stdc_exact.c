// FEATURES: pp.predef-std
// ORACLE: none
// C23 6.10.10.1 mandatory values for a hosted C23 implementation with UTF-16/32
// support (c23cc target, docs/DESIGN.md section 2 and C23/PP/Types.lean).
// The clang 15 oracle runs freestanding (__STDC_HOSTED__ 0) and predates the
// final C23 value, so the exact values are checked against c23cc only.
#include <stdio.h>
int main(void) {
  if (__STDC__ != 1) { puts("stdc"); return 1; }
  if (__STDC_VERSION__ != 202311L) { puts("version"); return 2; }
  if (__STDC_HOSTED__ != 1) { puts("hosted"); return 3; }
  if (__STDC_UTF_16__ != 1) { puts("utf16"); return 4; }
  if (__STDC_UTF_32__ != 1) { puts("utf32"); return 5; }
  puts("ok");
  return 0;
}
