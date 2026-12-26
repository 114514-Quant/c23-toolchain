// FEATURES: lang.func.prototype-conv lang.prog.multi-file
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic04_fn.c
#include <stdio.h>
extern int twice(int);
extern long combine(int, int);
int main(void) {
  printf("%d %ld\n", twice(21), combine(3, 4));
  return 0;
}
