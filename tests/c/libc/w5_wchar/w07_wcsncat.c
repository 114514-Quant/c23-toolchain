// FEATURES: libc.wchar.wcsncat
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t d[16] = L"xy";
  wchar_t *r = wcsncat(d, L"abc", 5);
  printf("%d %d\n", wcscmp(d, L"xyabc") == 0, r == d);
  wchar_t e[16] = L"q";
  wcsncat(e, L"abcdef", 2);
  printf("%d\n", wcscmp(e, L"qab") == 0);
  return 0;
}
