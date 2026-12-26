// hi8-ops: arithmetic on the high byte through %h0 — addb/subb/incb/decb/xorb,
// each with a read-modify-write "+a" constraint on %eax.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  unsigned int v = 0x0100;                 /* ah = 0x01 */
  __asm__ ("addb $2, %h0" : "+a"(v));      /* ah = 0x03 */
  printf("%u\n", v);                       /* 768 */
  unsigned int w = 0x0f00;                 /* ah = 0x0f */
  __asm__ ("xorb $0xff, %h0" : "+a"(w));   /* ah = 0xf0 */
  printf("%u\n", w);                       /* 0xf000 = 61440 */
  unsigned int x = 0x0900;                 /* ah = 0x09 */
  __asm__ ("incb %h0" : "+a"(x));          /* ah = 0x0a */
  __asm__ ("incb %h0" : "+a"(x));          /* ah = 0x0b */
  printf("%u\n", x);                       /* 0xb00 = 2816 */
  unsigned int y = 0x2000;                 /* ah = 0x20 */
  __asm__ ("subb $32, %h0" : "+a"(y));     /* ah = 0x00 */
  printf("%u\n", y);                       /* 0 */
  return 0;
}
