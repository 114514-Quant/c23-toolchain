// FEATURES: pp.embed-params
// ORACLE: none
// an empty resource with if_empty expands to the if_empty tokens
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/empty.bin" if_empty(0)
};
int main(void) {
  if (sizeof a != 1 || a[0] != 0) return 1;
  puts("embed if empty ok");
  return 0;
}
