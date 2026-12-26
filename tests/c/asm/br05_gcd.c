// asm/br05: Euclid gcd with idiv inside a loop
// FEATURES: lang.expr.div-mod lang.stmt.while lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br05.s
// ORACLE: any
#include <stdio.h>
extern long asm_gcd(long a, long b);
int main(void) {
  printf("%ld %ld %ld %ld\n", asm_gcd(48, 18), asm_gcd(17, 5), asm_gcd(100, 75), asm_gcd(7, 0));
  return 0;
}
