// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
#include <limits.h>
int main(void) {
  int a = 0;
  unsigned u = 0;
  long l = 0;
  long long ll = 0;
  short h = 0;
  if (sscanf("2147483647", "%d", &a) != 1 || a != INT_MAX) return 1;
  if (sscanf("-2147483648", "%d", &a) != 1 || a != INT_MIN) return 2;
  if (sscanf("4294967295", "%u", &u) != 1 || u != UINT_MAX) return 3;
  if (sscanf("9223372036854775807", "%ld", &l) != 1 || l != LONG_MAX) return 4;
  if (sscanf("-9223372036854775808", "%ld", &l) != 1 || l != LONG_MIN) return 5;
  if (sscanf("9223372036854775807", "%lld", &ll) != 1 || ll != LLONG_MAX) return 6;
  if (sscanf("32767", "%hd", &h) != 1 || h != SHRT_MAX) return 7;
  if (sscanf("-32768", "%hd", &h) != 1 || h != SHRT_MIN) return 8;
  return 0;
}
