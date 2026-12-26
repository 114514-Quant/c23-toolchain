// asm/p2/p2_12_strdata.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_12.s
#include <stdio.h>
extern char p2_greeting[];
extern char p2_short[];
extern int p2_first_char(void);
int main(void) {
  printf("%s\n", p2_greeting);
  printf("%s\n", p2_short);
  printf("%d\n", p2_first_char());
  return 0;
}
