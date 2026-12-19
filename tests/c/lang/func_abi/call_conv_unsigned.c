// FEATURES: lang.func.prototype-conv lang.type.unsigned-wrap lang.type.int-conv
// ORACLE: any
#include <stdio.h>
static unsigned long mix(unsigned a, unsigned long b, unsigned short c) {
  return (unsigned long)a * b + c;
}
int main(void) {
  printf("%lu\n", mix(0xFFFFFFFFu, 2UL, 65535));
  printf("%lu\n", mix(3u, 4UL, 5));
  return 0;
}
