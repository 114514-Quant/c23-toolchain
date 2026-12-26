// FEATURES: lang.gnu.alt-keywords
// ORACLE: gcc
// FILES: aux/al02_aux.c
// a renamed global defined here is reachable under its asm symbol from another TU.
#include <stdio.h>
extern int al02_bump(void);
int al02_var __asm__("al02_renamed") = 40;
int main(void) {
  al02_var += 1;
  printf("%d\n", al02_bump());
  return 0;
}
