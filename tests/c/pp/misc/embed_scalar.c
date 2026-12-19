// FEATURES: pp.embed
// ORACLE: none
// a single-byte #embed can initialize a scalar
#include <stdio.h>
int main(void) {
  int x =
#embed "aux/emb_abc.bin" limit(1)
  ;
  if (x != 'A') return 1;
  puts("embed scalar ok");
  return 0;
}
