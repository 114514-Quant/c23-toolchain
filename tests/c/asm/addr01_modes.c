// asm/addr01: base+index*scale addressing over a C array
// FEATURES: lang.decl.array-declarator lang.init.array lang.expr.subscript lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/addr01.s
// EXIT: 0
#include <stdio.h>
extern long asm_sum_at(const long *arr, long n);
extern long asm_get(const long *arr, long i);
extern long asm_get_next(const long *arr, long i);
int main(void) {
  long a[5] = {1, 2, 3, 4, 5};
  printf("%ld\n", asm_sum_at(a, 5));
  printf("%ld\n", asm_get(a, 2));
  printf("%ld\n", asm_get_next(a, 2));
  printf("%ld\n", asm_sum_at(a, 0));
  return 0;
}
