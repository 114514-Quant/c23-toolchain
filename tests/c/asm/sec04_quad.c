// asm/sec04: .quad symbol addresses: function pointer table in .data, used from asm and C
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.expr.call lang.decl.func-ptr
// FILES: aux/sec04.s
// EXIT: 0
#include <stdio.h>
extern long asm_dispatch(int which, long val);
extern long (*const asm_ops[2])(long);
int main(void) {
  printf("%ld %ld\n", asm_dispatch(0, 21), asm_dispatch(1, 41));
  printf("%ld\n", asm_ops[1](9));
  return 0;
}
