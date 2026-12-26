// p2/fix/asmprint/ext_ops: zero/sign extension must print movzbl/movsbl/movzwq/
//   movslq with the source named at its own width (e.g. movslq %eax, %rcx,
//   movzbl %dil, %eax), so the emitted .s assembles with GNU as.
// FEATURES: lang.expr.cast
#include <stdio.h>
int main(void) {
  signed char sc = -3;
  unsigned char uc = 250;
  short sh = -300;
  unsigned short ush = 65000;
  int i = -100000;
  long l1 = sc;   /* movsbl */
  long l2 = uc;   /* movzbl */
  long l3 = sh;   /* movswq */
  long l4 = ush;  /* movzwq */
  long l5 = i;    /* movslq */
  int i2 = uc;    /* movzbl %dil, %eax */
  printf("%ld %ld %ld %ld %ld %d\n", l1, l2, l3, l4, l5, i2);
  return 0;
}
