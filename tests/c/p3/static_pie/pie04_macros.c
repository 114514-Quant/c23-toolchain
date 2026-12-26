// FEATURES: pp.obj-macro
// MODE: run
// CFLAGS: -fPIE -pie
// __PIE__ / __pie__ are predefined for -fPIE -pie (GCC semantics: value 2 for
// the default -fPIE model), together with __PIC__ / __pic__.
#include <stdio.h>
int main(void) {
#if !defined(__PIE__) || !defined(__pie__)
  puts("missing pie macros");
  return 1;
#elif __PIE__ != 2 || __pie__ != 2
  puts("wrong pie macro values");
  return 1;
#elif !defined(__PIC__) || __PIC__ != 2
  puts("missing pic macros");
  return 1;
#else
  printf("pie=%d pic=%d\n", __PIE__, __PIC__);
  return 0;
#endif
}
