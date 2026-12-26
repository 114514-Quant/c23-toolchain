// FEATURES: pp.defined
// MODE: run
// C23 6.10.1: defined X and defined(X) both yield 1/0
#define FOO
#define BAR 2
#include <stdio.h>
int main(void) {
#if defined FOO && defined(BAR)
  puts("both");
#endif
#if !defined(BAZ) && !defined BAZ
  puts("none");
#endif
#if defined FOO == defined BAR
  puts("equal");
#endif
  return 0;
}
