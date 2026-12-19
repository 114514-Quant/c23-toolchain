// FEATURES: lang.type.int-conv
// MODE: run
// 6.2.6.1p3-4 - the object representation is readable as unsigned char;
// the value 1 has exactly one nonzero byte whatever the byte order
#include <stdio.h>
int main(void) {
  int one = 1;
  unsigned char *p = (unsigned char *)&one;
  int nonzero = 0, garbage = 0;
  for (unsigned k = 0; k < sizeof(int); k++) {
    if (p[k] == 1) nonzero++;
    else if (p[k] != 0) garbage = 1;
  }
  int i = 0;
  unsigned char *q = (unsigned char *)&i;
  for (unsigned k = 0; k < sizeof(int); k++) q[k] = 0xFF;
  printf("%d %d %d\n", nonzero == 1 && garbage == 0, i == -1, one == 1);
  return (nonzero == 1 && garbage == 0 && i == -1) ? 0 : 1;
}
