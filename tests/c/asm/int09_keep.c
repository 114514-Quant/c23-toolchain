// asm/int09: push/pop and callee-saved %rbx across a C call
// FEATURES: lang.func.definition lang.expr.call lang.decl.linkage-multi-tu
// FILES: aux/int09.s
// ORACLE: any
#include <stdio.h>
extern long asm_keep(long v);
int c_touch(void) { return 111; }
int main(void) {
  printf("%ld\n", asm_keep(41));
  return 0;
}
