// FEATURES: libc.wchar.wcstol
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"101";
  wchar_t *e;
  { long r_ = wcstol(s, &e, 2); printf("%ld %d\n", r_, (int)(e - s)); }
  s = L"17";
  { long r_ = wcstol(s, &e, 8); printf("%ld %d\n", r_, (int)(e - s)); }
  s = L"z";
  printf("%ld\n", wcstol(s, &e, 36));
  s = L"0x1f";
  { long r_ = wcstol(s, &e, 16); printf("%ld %d\n", r_, (int)(e - s)); }
  s = L"010";
  printf("%ld\n", wcstol(s, &e, 0));
  s = L"0x10";
  printf("%ld\n", wcstol(s, &e, 0));
  s = L"  +42";
  { long r_ = wcstol(s, &e, 10); printf("%ld %d\n", r_, (int)(e - s)); }
  s = L"-7";
  printf("%ld\n", wcstol(s, &e, 10));
  return 0;
}
