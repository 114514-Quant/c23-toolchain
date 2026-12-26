// FEATURES: lang.func.recursion lang.prog.multi-file
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic15_parity.c
#include <stdio.h>
extern int isEven(int);
extern int isOdd(int);
int main(void) {
  printf("%d %d\n", isEven(10), isOdd(7));
  return 0;
}
