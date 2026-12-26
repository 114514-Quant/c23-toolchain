// FEATURES: libc.wchar.wcsspn libc.wchar.wcscspn libc.wchar.wcspbrk
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  if (wcsspn(L"ababxy", L"ab") != 4) return 1;
  if (wcsspn(L"ababxy", L"") != 0) return 2;
  if (wcsspn(L"ababxy", L"xyz") != 0) return 3;
  if (wcsspn(L"", L"ab") != 0) return 4;
  if (wcscspn(L"ababxy", L"xy") != 4) return 5;
  if (wcscspn(L"ababxy", L"") == 0) return 6;  /* length of the string */
  if (wcscspn(L"ababxy", L"ab") != 0) return 7;
  const wchar_t *s = L"ababxy";
  if (wcspbrk(s, L"yx") != s + 4) return 8;
  if (wcspbrk(s, L"z") != NULL) return 9;
  if (wcspbrk(s, L"ba") != s) return 10;
  return 0;
}
