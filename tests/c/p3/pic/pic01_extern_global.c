// FEATURES: lang.decl.storage-extern lang.prog.multi-file
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic01_data.c
#include <stdio.h>
extern int counter;
int bump(void);
int main(void) {
  counter += 5;
  int before = counter;   /* sequenced: argument evaluation order is unspecified */
  int calls = bump();
  printf("%d %d\n", before, calls);
  printf("%d\n", counter);
  return 0;
}
