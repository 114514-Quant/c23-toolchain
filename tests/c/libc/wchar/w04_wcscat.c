// FEATURES: libc.wchar.wcscat libc.wchar.wcscmp
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t buf[32] = L"foo";
  wchar_t *r = wcscat(buf, L"bar");
  if (r != buf) return 1;
  if (wcscmp(buf, L"foobar") != 0) return 2;
  /* concatenating an empty string changes nothing */
  wcscat(buf, L"");
  if (wcscmp(buf, L"foobar") != 0) return 3;
  return 0;
}
