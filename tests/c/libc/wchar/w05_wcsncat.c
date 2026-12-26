// FEATURES: libc.wchar.wcsncat libc.wchar.wcslen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t buf[32] = L"ab";
  wchar_t *r = wcsncat(buf, L"cdefgh", 3);
  if (r != buf) return 1;
  /* exactly n characters are appended, then a null terminator */
  if (wcscmp(buf, L"abcde") != 0) return 2;
  if (wcslen(buf) != 5) return 3;
  /* n larger than source: whole source plus terminator */
  wchar_t buf2[32] = L"x";
  wcsncat(buf2, L"y", 10);
  if (wcscmp(buf2, L"xy") != 0) return 4;
  /* n = 0 appends nothing (not even a terminator) */
  wchar_t buf3[8] = L"z";
  wcsncat(buf3, L"q", 0);
  if (wcscmp(buf3, L"z") != 0) return 5;
  return 0;
}
