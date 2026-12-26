// p2/strdedup/interior: pointers into the middle of merged literals
// (offset references) must be relocated to the merged copy as well.
// FEATURES: lang.link.sections lang.expr.string-literal-obj
// FILES: aux/strdup_tail.c
#include <stdio.h>
#include <string.h>
const char *tail_of(void);  // aux: returns "prefix:tail" + 7 from another TU
int main(void) {
  const char *msg = "prefix:tail";
  const char *t = msg + 7;
  if (strcmp(t, "tail") != 0) return 1;
  if (msg[6] != ':') return 2;
  const char *xt = tail_of();
  if (strcmp(xt, "tail") != 0) return 3;
  // both interior pointers may or may not be the same object (each TU's literal
  // is merged by the linker), but both must read the same bytes
  if (memcmp(t, xt, 5) != 0) return 4;
  return 0;
}
