// FEATURES: pp.embed pp.embed-params
// ORACLE: none
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/emb_5.bin" limit(3)
};
int main(void) {
  if (sizeof a != 3) return 1;
  if (a[0] != 1 || a[1] != 2 || a[2] != 3) return 2;
  printf("limit ok\n");
  return 0;
}
