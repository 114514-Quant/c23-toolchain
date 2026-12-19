// FEATURES: libc.wchar.wcslen libc.stddef.wchar_t
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  if (wcslen(L"") != 0) return 1;
  if (wcslen(L"a") != 1) return 2;
  if (wcslen(L"hello") != 5) return 3;
  const wchar_t *p = L"wide\0string";
  if (wcslen(p) != 4) return 4;
  wchar_t buf[8] = {0};
  buf[0] = 'x';
  buf[1] = 'y';
  if (wcslen(buf) != 2) return 5;
  return 0;
}
