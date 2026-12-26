// FEATURES: pp.include-quote pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: any
// __FILE__ used in a macro body that was #defined in a HEADER must report
// the file of the INVOCATION, not the header's own name.  The comparison is
// done against __FILE__ taken directly at the same call site, so the test
// is independent of how the compiler spells the path.
#include <stdio.h>
#include <string.h>
#include "aux/ppline_hdr.h"
int main(void) {
  const char *direct = __FILE__;
  const char *via_macro = WHAT();
  if (strcmp(direct, via_macro) != 0) {
    printf("direct=%s via_macro=%s\n", direct, via_macro);
    return 1;
  }
  /* the invocation file must name THIS source file, not the header */
  const char *base = strrchr(direct, '/');
  base = base ? base + 1 : direct;
  if (strcmp(base, "file_macro_use.c") != 0) {
    printf("base=%s\n", base);
    return 2;
  }
  puts("file macro use ok");
  return 0;
}
