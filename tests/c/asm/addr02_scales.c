// asm/addr02: scale-2/scale-4 addressing with sign-extending loads
// FEATURES: lang.type.int-sizes lang.decl.array-declarator lang.init.array lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/addr02.s
// EXIT: 0
#include <stdio.h>
extern long asm_pick16(const short *arr, long i);
extern long asm_pick32(const int *arr, long i);
int main(void) {
  short s[4] = {-1, 2, -3, 4};
  int t[4] = {10, 20, 30, 40};
  printf("%ld %ld %ld\n", asm_pick16(s, 0), asm_pick16(s, 2), asm_pick16(s, 1));
  printf("%ld %ld\n", asm_pick32(t, 0), asm_pick32(t, 2));
  return 0;
}
