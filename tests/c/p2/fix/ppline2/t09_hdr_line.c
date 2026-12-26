// FEATURES: pp.line pp.include-macro pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// Inside an included header, __LINE__/__FILE__ report the header's own
// position; macros defined in the header but invoked after #line report
// the includer's presumed position (gcc 13).
#include <stdio.h>
#include <string.h>
#include "aux/ppline2_hdr.h"
int main(void) {
  if (hdr_line != 12) { printf("hdr_line=%d\n", hdr_line); return 2; }
  if (strstr(hdr_file, "ppline2_hdr.h") == 0) { printf("hdr_file=%s\n", hdr_file); return 3; }
#line 500 "real.c"
  int a = WHERE();
  const char *f = WHAT();
  if (a != 500) { printf("a=%d\n", a); return 4; }
  if (strcmp(f, "real.c") != 0) { printf("f=%s\n", f); return 5; }
  puts("header line ok");
  return 0;
}
