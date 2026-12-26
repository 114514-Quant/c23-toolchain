// FEATURES: lang.decl.storage-static lang.func.definition
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
static int a = 11;
static long b = 1000;
static void inc(void) { a++; b += a; }
int main(void) {
  inc(); inc(); inc();
  printf("%d %ld\n", a, b);
  return 0;
}
