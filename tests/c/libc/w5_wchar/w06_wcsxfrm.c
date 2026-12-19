// FEATURES: libc.wchar.wcsxfrm
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t buf[16];
  size_t r = wcsxfrm(buf, L"abc", 16);
  printf("%zu %d\n", r, wcscmp(buf, L"abc") == 0);
  r = wcsxfrm(buf, L"abc", 2); /* n too small: only the length is reliable */
  printf("%zu\n", r);
  r = wcsxfrm(buf, L"", 16);
  printf("%zu %d\n", r, buf[0] == 0);
  return 0;
}
