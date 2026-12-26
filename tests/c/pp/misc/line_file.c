// FEATURES: pp.line pp.predef-file-line
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
#line 200 "fake.c"
  int b = __LINE__;
  const char *f = __FILE__;
  /* #line changes the reported line number and file name */
  if (b != 200) { puts("line"); return 1; }
  if (strcmp(f, "fake.c") != 0) { puts("file"); return 2; }
  puts("line file ok");
  return 0;
}
