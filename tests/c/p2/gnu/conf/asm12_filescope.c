// FEATURES: lang.gnu.asm-basic
// MODE: run
#include <stdio.h>

/* file-scope basic asm defines a function and a data symbol */
__asm__(".text\n.globl cu_add3\ncu_add3:\n\tleaq 3(%rdi), %rax\n\tret\n");
__asm__(".data\n.globl cu_val\ncu_val: .quad 77\n");

long cu_add3(long);
extern long cu_val;

int main(void) {
  printf("%ld\n", cu_add3(39));
  printf("%ld\n", cu_val);
  return 0;
}
