// r12: extended asm — register-size modifiers %b0 %w0 %k0 %h0, named operands %[name],
// the matching-digit constraint "0", read-modify-write "+r", and the %= escape (a number
// unique to each asm instance: the same template text is used twice and must not collide).
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  unsigned int v = 0x100;
  __asm__ ("incb %b0" : "+r"(v));   /* low byte: 0x101 */
  __asm__ ("incw %w0" : "+r"(v));   /* 0x102 */
  __asm__ ("incl %0" : "+r"(v));    /* 0x103 */
  printf("%d\n", v);                /* 259 */
  unsigned int h = 0x00ff;
  __asm__ ("movb $1, %h0" : "+a"(h));  /* high byte of %eax: 0x1ff */
  printf("%d\n", h);                /* 511 */
  long src = 5, dst = 0;
  __asm__ ("movq %[s], %[d]" : [d] "=r" (dst) : [s] "r" (src));
  printf("%ld\n", dst);             /* 5 */
  int in = 21, out = 0;
  __asm__ ("movl %1, %0\n\taddl %1, %0" : "=r" (out) : "0" (in));
  printf("%d\n", out);              /* 42 */
  int n1 = 2, n2 = 3;
  __asm__ volatile ("L%=a:\n\tdecl %0\n\tjnz L%=a" : "+r" (n1));
  __asm__ volatile ("L%=a:\n\tdecl %0\n\tjnz L%=a" : "+r" (n2));
  printf("%d %d\n", n1, n2);        /* 0 0 */
  return 0;
}
