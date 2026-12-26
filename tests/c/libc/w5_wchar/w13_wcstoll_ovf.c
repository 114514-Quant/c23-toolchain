// FEATURES: libc.wchar.wcstoll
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
  long long v = wcstoll(L"9223372036854775808", &e, 10);
  printf("%d %d\n", v == LLONG_MAX, errno == ERANGE);
  errno = 0;
  v = wcstoll(L"-9223372036854775808", &e, 10);
  printf("%d %d\n", v == LLONG_MIN, errno == 0);
  errno = 0;
  v = wcstoll(L"-9223372036854775809", &e, 10);
  printf("%d %d\n", v == LLONG_MIN, errno == ERANGE);
  return 0;
}
