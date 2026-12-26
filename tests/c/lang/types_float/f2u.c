// FEATURES: lang.type.float-conv
// MODE: run
// real floating -> unsigned integer conversions
#include <stdio.h>

int main(void) {
  printf("%u\n", (unsigned)3.9f);
  printf("%u\n", (unsigned)0.5f);
  printf("%u\n", (unsigned)2914.5);
  printf("%u\n", (unsigned)1.5e9f);
  printf("%lu\n", (unsigned long)4.0e9f);
  printf("%lu\n", (unsigned long)1e10);
  printf("%llu\n", (unsigned long long)9.5e18);
  printf("%llu\n", (unsigned long long)1.5e19);
  return 0;
}
