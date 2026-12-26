// FEATURES: libc.stdio.sscanf
/* extreme integer values (C23 7.21.6.2 with 7.20 limits) */
#include <limits.h>
#include <stdio.h>
int main(void) {
  int a = 0;
  unsigned u = 0;
  long long ll = 0;
  unsigned long long ull = 0;
  if (sscanf("2147483647", "%d", &a) != 1 || a != INT_MAX) return 1;
  if (sscanf("-2147483648", "%d", &a) != 1 || a != INT_MIN) return 2;
  if (sscanf("4294967295", "%u", &u) != 1 || u != UINT_MAX) return 3;
  if (sscanf("0x7fffffff", "%i", &a) != 1 || a != INT_MAX) return 4;
  if (sscanf("9223372036854775807", "%lld", &ll) != 1 || ll != LLONG_MAX) return 5;
  if (sscanf("-9223372036854775808", "%lld", &ll) != 1) return 6;
  if (ll != LLONG_MIN) return 6;
  if (sscanf("18446744073709551615", "%llu", &ull) != 1 || ull != ULLONG_MAX) return 7;
  if (sscanf("0xffffffffffffffff", "%llx", &ull) != 1 || ull != ULLONG_MAX) return 8;
  return 0;
}
