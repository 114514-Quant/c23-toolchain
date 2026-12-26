// FEATURES: libc.wchar.wcstod
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"3.5";
  wchar_t *e;
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, (int)(e - s)); }
  s = L"  -2.5e2";
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, (int)(e - s)); }
  s = L"1e-2";
  printf("%.2f\n", wcstod(s, &e));
  s = L"42";
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, (int)(e - s)); }
  s = L"abc";
  { double r_ = wcstod(s, &e); printf("%.1f %d\n", r_, e == s); }
  return 0;
}
