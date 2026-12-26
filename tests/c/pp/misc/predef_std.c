// FEATURES: pp.predef-std
// ORACLE: any
#include <stdio.h>
int main(void) {
  if (__STDC__ != 1) { puts("std"); return 1; }
#if __STDC_VERSION__ < 201112L
  puts("old version");
  return 2;
#endif
#ifndef __STDC_UTF_16__
  puts("no utf16");
  return 3;
#endif
#ifndef __STDC_UTF_32__
  puts("no utf32");
  return 4;
#endif
#ifndef __STDC_HOSTED__
  puts("no hosted");
  return 5;
#endif
  puts("predef ok");
  return 0;
}
