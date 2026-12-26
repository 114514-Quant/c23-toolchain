// asm/sec02: .rodata string and table read from asm and C
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.expr.call lang.type.int-sizes
// FILES: aux/sec02.s
// EXIT: 0
#include <stdio.h>
extern const char *asm_msg(void);
extern int asm_table_get(int i);
int main(void) {
  printf("%s\n", asm_msg());
  printf("%d %d %d\n", asm_table_get(0), asm_table_get(1), asm_table_get(2));
  return 0;
}
