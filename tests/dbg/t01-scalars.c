/* L3-DBG2-CG: scalar locals of every basic type carry DWARF locations. */
#include <stdio.h>
int main(void) {
  int i = 42;
  char c = 'A';
  signed char sc = -5;
  unsigned char uc = 250;
  short s = -300;
  long l = 123456789L;
  unsigned u = 4000000000u;
  float f = 1.5f;
  double d = 2.25;
  _Bool b = 1;
  printf("%d %c %d %u %d %ld %u %.1f %.2f %d\n",
         i, c, sc, uc, s, l, u, f, d, (int)b);
  return 0;
}
/* EXPECT: 42 A -5 250 -300 123456789 4000000000 1.5 2.25 1 */
