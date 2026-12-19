// FEATURES: pp.predef-std
// ORACLE: any
// C23 6.10.10.1: the mandatory predefined macros are always defined.
#include <stdio.h>
int main(void) {
#if !defined(__STDC__) || !defined(__STDC_VERSION__) || !defined(__STDC_HOSTED__)
  puts("missing mandatory");
  return 1;
#endif
#if !defined(__STDC_UTF_16__) || !defined(__STDC_UTF_32__)
  puts("missing utf");
  return 2;
#endif
  puts("ok");
  return 0;
}
