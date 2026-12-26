// asm/call02: assembly calls printf with a .rodata format string
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.expr.call lang.type.int-sizes
// FILES: aux/call02.s
// EXIT: 0
#include <stdio.h>
extern void asm_print_twice(long v);
int main(void) {
  asm_print_twice(7);
  asm_print_twice(-3);
  return 0;
}
