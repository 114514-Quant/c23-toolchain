// FEATURES: pp.embed pp.embed-params
// ORACLE: none
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/empty.bin" if_empty(42)
};
int main(void) {
  if (sizeof a != 1 || a[0] != 42) return 1;
  printf("empty ok\n");
  return 0;
}
