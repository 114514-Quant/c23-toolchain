// FEATURES: libc.wchar.wcstol
// MODE: run
// EXIT: 0
// ORACLE: any
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t *e;
  errno = 0;
  long v = wcstol(L"99999999999999999999", &e, 10);
  printf("%d %d\n", v == LONG_MAX, errno == ERANGE);
  errno = 0;
  v = wcstol(L"-99999999999999999999", &e, 10);
  printf("%d %d\n", v == LONG_MIN, errno == ERANGE);
  errno = 0;
  v = wcstol(L"9223372036854775807", &e, 10);
  printf("%d %d\n", v == LONG_MAX, errno == 0);
  errno = 0;
  v = wcstol(L"-9223372036854775808", &e, 10);
  printf("%d %d\n", v == LONG_MIN, errno == 0);
  return 0;
}
