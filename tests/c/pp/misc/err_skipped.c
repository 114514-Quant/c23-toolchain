// FEATURES: pp.error pp.nesting
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 0
#error must not fire
#elif 1
  puts("taken");
#else
#error must not fire either
#endif
#ifdef UNDEFINED_MACRO_42
#error no
#endif
#if 1
#if 0
#error nested skip
#endif
  puts("inner ok");
#endif
  return 0;
}
