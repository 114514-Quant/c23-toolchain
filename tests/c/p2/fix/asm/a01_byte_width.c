// a01: a char asm operand is named at byte width by default (%al), so byte
// arithmetic wraps within 8 bits and never disturbs the rest of the register.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned char c = 0xf0;
  __asm__ ("incb %0" : "+r" (c));      /* 0xf1 */
  printf("%u\n", c);                   /* 241 */
  c = 0xff;
  __asm__ ("addb $1, %0" : "+r" (c));  /* wraps to 0x00 */
  printf("%u\n", c);                   /* 0 */
  return 0;
}
