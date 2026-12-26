// FEATURES: libc.wchar.wcstod
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"0x1p4";
  wchar_t *e;
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, (int)(e - s)); }
  s = L"0x1.8p0";
  printf("%.1f\n", wcstod(s, &e));
  s = L"0x10";
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, (int)(e - s)); }
  return 0;
}
