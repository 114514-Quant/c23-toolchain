// FEATURES: lang.type.float-conv
// MODE: run
// double -> long long truncation, large magnitudes
#include <stdio.h>

int main(void) {
  printf("%lld\n", (long long)1e18);
  printf("%lld\n", (long long)-1.5e18);
  printf("%lld\n", (long long)2.5e18);
  printf("%lld\n", (long long)9.2e18);
  printf("%lld\n", (long long)-9.2e18);
  printf("%lld\n", (long long)0.9999999999999999);
  printf("%lld\n", (long long)-0.9999999999999999);
  printf("%lld\n", (long long)123.456);
  printf("%lld\n", (long long)-123.456);
  return 0;
}
