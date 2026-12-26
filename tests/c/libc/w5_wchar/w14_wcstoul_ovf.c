// FEATURES: libc.wchar.wcstoul libc.wchar.wcstoull
// MODE: run
// EXIT: 0
// ORACLE: any
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t *e;
  unsigned long v = wcstoul(L"4294967296", &e, 10);
  printf("%lu\n", v);
  errno = 0;
  v = wcstoul(L"-1", &e, 10);
  printf("%lu %d\n", v, errno == 0);
  errno = 0;
  v = wcstoul(L"18446744073709551616", &e, 10);
  printf("%lu %d\n", v == ULONG_MAX, errno == ERANGE);
  errno = 0;
  unsigned long long w = wcstoull(L"18446744073709551615", &e, 10);
  printf("%d %d\n", w == ULLONG_MAX, errno == 0);
  errno = 0;
  w = wcstoull(L"18446744073709551616", &e, 10);
  printf("%d %d\n", w == ULLONG_MAX, errno == ERANGE);
  return 0;
}
