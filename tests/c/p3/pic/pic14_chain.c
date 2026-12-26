// FEATURES: lang.prog.multi-file lang.expr.call
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic14_a.c aux/pic14_b.c
#include <stdio.h>
extern int fa(int);
extern int fb(int);
int main(void) {
  printf("%d\n", fa(fb(fa(2))));
  return 0;
}
