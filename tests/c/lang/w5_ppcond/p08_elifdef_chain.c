// FEATURES: pp.elifdef
// MODE: run
// C23 6.10.1: #elifdef tests definedness, #elifndef tests non-definedness
#define HAVE_B
#include <stdio.h>
int main(void) {
#ifdef HAVE_A
  puts("a");
#elifdef HAVE_B
  puts("b");
#elifdef HAVE_C
  puts("c");
#else
  puts("d");
#endif
#ifdef HAVE_A
  puts("a2");
#elifndef HAVE_B
  puts("b2");
#else
  puts("e2");
#endif
  return 0;
}
