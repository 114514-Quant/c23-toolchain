// FEATURES: libc.wchar.wcscoll libc.wchar.wcsxfrm
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  /* In the "C" locale collation is by code unit, like wcscmp. */
  if (wcscoll(L"abc", L"abc") != 0) return 1;
  if (wcscoll(L"abc", L"abd") >= 0) return 2;
  if (wcscoll(L"abd", L"abc") <= 0) return 3;
  if (wcscoll(L"ab", L"abc") >= 0) return 4;

  /* wcsxfrm: the transformed strings order like the originals. */
  wchar_t x[16], y[16];
  size_t nx = wcsxfrm(x, L"abc", 16);
  size_t ny = wcsxfrm(y, L"abd", 16);
  if (nx == 0 || ny == 0) return 5;
  if (wcscmp(x, y) >= 0) return 6;
  if (wcsxfrm(x, L"abe", 16) == 0) return 7;
  if (wcscmp(x, y) <= 0) return 8;
  return 0;
}
