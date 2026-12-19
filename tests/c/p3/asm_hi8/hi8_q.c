// hi8-q: the "Q" constraint (any of a/b/c/d) combined with the %h0 modifier —
// the allocator picks one of the four abcd registers and the template uses its high byte.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  unsigned int q = 0x00ff;
  __asm__ ("movb $7, %h0" : "+Q"(q));  /* high byte of the chosen abcd reg = 7 */
  printf("%d\n", q);                   /* 0x7ff = 2047 */
  unsigned int r = 0x0300;
  __asm__ ("addb $1, %h0" : "+Q"(r));  /* high byte 0x03 -> 0x04 */
  printf("%d\n", r);                   /* 0x400 = 1024 */
  return 0;
}
