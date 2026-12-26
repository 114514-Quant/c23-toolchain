// FEATURES: pp.embed
// ORACLE: none
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/emb_abc.bin"
};
int main(void) {
  if (sizeof a != 3) return 1;
  if (a[0] != 'A' || a[1] != 'B' || a[2] != 'C') return 2;
  printf("embed ok\n");
  return 0;
}
