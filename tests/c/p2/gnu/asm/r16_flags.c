// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* "cc" clobber: compare and materialise ZF with sete */
  long a = 5, b = 5, eq = 2, ne = 2;
  __asm__ ("cmpq %2, %1\n\tsete %b0" : "=q"(eq), "+r"(a) : "r"(b) : "cc");
  __asm__ ("cmpq %2, %1\n\tsete %b0" : "=q"(ne), "+r"(a) : "r"(4L) : "cc");
  printf("%ld %ld\n", eq, ne);
  return 0;
}
