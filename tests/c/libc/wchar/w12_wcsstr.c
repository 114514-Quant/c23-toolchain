// FEATURES: libc.wchar.wcsstr libc.wchar.wcslen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  const wchar_t *h = L"abcabcdef";
  if (wcsstr(h, L"") != h) return 1;
  if (wcsstr(h, L"abc") != h) return 2;
  if (wcsstr(h, L"cde") != h + 5) return 3;
  if (wcsstr(h, L"abcdef") != h + 3) return 4;
  if (wcsstr(h, L"abcdefg") != NULL) return 5;
  if (wcsstr(h, L"x") != NULL) return 6;
  const wchar_t *e = L"";
  if (wcsstr(e, L"a") != NULL) return 7;
  if (wcsstr(e, L"") != e) return 8;
  return 0;
}
