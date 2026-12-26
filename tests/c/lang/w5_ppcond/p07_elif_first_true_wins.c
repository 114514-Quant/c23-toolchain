// FEATURES: pp.elif
// MODE: run
// C23 6.10.1: the first true group of an #if/#elif chain is taken, later ones are skipped
#define A 1
#define B 1
#include <stdio.h>
int main(void) {
#if A
  puts("first");
#elif B
  puts("second");
#else
  puts("third");
#endif
#if 0
  puts("no1");
#elif 0
  puts("no2");
#elif 1
  puts("yes");
#elif 1
  puts("no3");
#endif
  return 0;
}
