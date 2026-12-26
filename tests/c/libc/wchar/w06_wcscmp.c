// FEATURES: libc.wchar.wcscmp libc.wchar.wcsncmp
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  if (wcscmp(L"abc", L"abc") != 0) return 1;
  if (wcscmp(L"abc", L"abd") >= 0) return 2;
  if (wcscmp(L"abd", L"abc") <= 0) return 3;
  if (wcscmp(L"ab", L"abc") >= 0) return 4;  /* prefix sorts first */
  if (wcscmp(L"abc", L"ab") <= 0) return 5;
  if (wcscmp(L"", L"") != 0) return 6;
  if (wcscmp(L"", L"a") >= 0) return 7;
  /* comparison is by wchar_t values */
  if (wcscmp(L"\x100", L"\xff") <= 0) return 8;
  /* wcsncmp */
  if (wcsncmp(L"abcdef", L"abcxyz", 3) != 0) return 9;
  if (wcsncmp(L"abcdef", L"abcxyz", 4) >= 0) return 10;
  if (wcsncmp(L"abc", L"abc", 10) != 0) return 11;
  if (wcsncmp(L"ab", L"abc", 3) >= 0) return 12;
  return 0;
}
