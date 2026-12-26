// FEATURES: lang.type.int-conv
// MODE: run
// 6.2.6.2p2 - C23 mandates a two's complement representation for signed
// integer types
#include <stdio.h>
int main(void) {
  int i = -1;
  unsigned char *p = (unsigned char *)&i;
  int all_ones = 1;
  for (int k = 0; k < (int)sizeof(int); k++) {
    if (p[k] != 0xFF) all_ones = 0;
  }
  int neg_one = (~0 == -1);
  unsigned u = (unsigned)-1;
  printf("%d %d %d\n", all_ones, neg_one, u == 4294967295u);
  return (all_ones && neg_one && u == 4294967295u) ? 0 : 1;
}
