// FEATURES: pp.include-quote pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: any
// __LINE__ used in a macro body that was #defined in a HEADER must still
// report the line of the invocation in the including file (this is exactly
// the <assert.h> bug: assert() used to report assert.h's own line).
#include <stdio.h>
#include "aux/ppline_hdr.h"
int main(void) {
  /* WHERE is defined in aux/ppline_hdr.h, invoked here on line 11 */
  int a = WHERE();
  if (a != 11) { printf("a=%d\n", a); return 1; }
  int b = WHERE();
  if (b != 13) { printf("b=%d\n", b); return 2; }
  puts("hdr macro line ok");
  return 0;
}
