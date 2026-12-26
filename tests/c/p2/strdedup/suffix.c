// p2/strdedup/suffix: a literal that is a suffix of another may be tail-merged
// (GNU ld behaviour) or kept separate; either way every reference must read the
// correct bytes, including through an interior pointer into the longer literal.
// FEATURES: lang.expr.string-literal-obj lang.link.sections
#include <stdio.h>
#include <string.h>
int main(void) {
  const char *full = "abcdef";
  const char *tail = "def";
  const char *mid  = "cdef";
  if (strcmp(full, "abcdef") != 0) return 1;
  if (strcmp(tail, "def") != 0) return 2;
  if (strcmp(mid, "cdef") != 0) return 3;
  // interior pointers into the long literal are always valid
  if (memcmp(full + 3, "def\0", 4) != 0) return 4;
  if (memcmp(full + 2, "cdef", 4) != 0) return 5;
  if (full[6] != '\0') return 6;
  // tail-merging is optional: if it happened, tail == full+3; both outcomes are
  // conforming, so only check consistency of the two views
  if (tail == full + 3 && memcmp(tail, full + 3, 4) != 0) return 7;
  return 0;
}
