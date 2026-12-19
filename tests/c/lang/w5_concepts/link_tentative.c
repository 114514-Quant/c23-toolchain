// FEATURES: lang.decl.tentative
// MODE: run
// 6.9.2p2 - several tentative definitions and one definition name one object
#include <stdio.h>
int t;
int t;
int t = 7;
int main(void) {
  t++;
  printf("%d\n", t);
  return 0;
}
