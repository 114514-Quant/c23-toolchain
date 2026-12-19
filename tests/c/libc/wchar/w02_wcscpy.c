// FEATURES: libc.wchar.wcscpy libc.wchar.wcslen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t dst[16];
  const wchar_t *src = L"copy me";
  wchar_t *r = wcscpy(dst, src);
  if (r != dst) return 1;
  if (wcscmp(dst, L"copy me") != 0) return 2;
  if (wcslen(dst) != 7) return 3;
  /* empty string */
  wcscpy(dst, L"");
  if (dst[0] != L'\0') return 4;
  return 0;
}
