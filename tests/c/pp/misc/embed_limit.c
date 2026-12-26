// FEATURES: pp.embed-params
// ORACLE: none
// limit(N) takes at most the first N bytes; the operand is a constant expression
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/emb_num.bin" limit(2)
};
static const unsigned char b[] = {
#embed "aux/emb_num.bin" limit(1 + 1)
};
int main(void) {
  if (sizeof a != 2 || a[0] != 1 || a[1] != 2) return 1;
  if (sizeof b != 2 || b[0] != 1 || b[1] != 2) return 2;
  puts("embed limit ok");
  return 0;
}
