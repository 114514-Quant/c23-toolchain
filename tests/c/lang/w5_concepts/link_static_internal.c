// FEATURES: lang.decl.storage-static
// MODE: run
// 6.2.2p2 - file-scope static gives internal linkage; the object and the
// function are visible from their declarations to the end of the TU
#include <stdio.h>
static int counter = 100;
static int bump(void) { counter++; return counter; }
int main(void) {
  printf("%d\n", bump());
  printf("%d\n", bump());
  return 0;
}
