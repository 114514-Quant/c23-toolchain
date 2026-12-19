// hi8-basic: the %h0 modifier on each of the four fixed constraints a/c/d/b —
// the template operand renders to the high byte of %eax/%ecx/%edx/%ebx.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  unsigned int a = 0x00ff;
  __asm__ ("movb $1, %h0" : "+a"(a));  /* ah = 1 -> 0x1ff */
  printf("%d\n", a);                   /* 511 */
  unsigned int c = 0x00ff;
  __asm__ ("movb $2, %h0" : "+c"(c));  /* ch = 2 -> 0x2ff */
  printf("%d\n", c);                   /* 767 */
  unsigned int d = 0x00ff;
  __asm__ ("movb $3, %h0" : "+d"(d));  /* dh = 3 -> 0x3ff */
  printf("%d\n", d);                   /* 769+254 = 1023 */
  unsigned int b = 0x00ff;
  __asm__ ("movb $4, %h0" : "+b"(b));  /* bh = 4 -> 0x4ff */
  printf("%d\n", b);                   /* 1027 */
  return 0;
}
