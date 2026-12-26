// FEATURES: libc.wchar.swscanf
// MODE: run
// EXIT: 0
// ORACLE: none
// swscanf basic conversions
#include <wchar.h>
int main(void) {
  int a, b, n;
  wchar_t s[16];
  wchar_t c = 0; /* init: some %c implementations touch only the low byte */
  /* %d */
  if (swscanf(L"12 34", L"%d %d", &a, &b) != 2) return 1;
  if (a != 12 || b != 34) return 2;
  /* negative */
  if (swscanf(L"-5", L"%d", &a) != 1 || a != -5) return 3;
  /* %ls into a wide buffer */
  if (swscanf(L"  hello  ", L"%ls", s) != 1) return 4;
  if (s[0] != L'h' || s[1] != L'e' || s[2] != L'l' || s[3] != L'l' ||
      s[4] != L'o' || s[5] != 0) return 5;
  /* %c reads one wide character */
  if (swscanf(L"xy", L"%c", &c) != 1) return 6;
  if (c != L'x') return 7;
  /* return value counts assignments */
  if (swscanf(L"7", L"%d", &a) != 1 || a != 7) return 8;
  /* matching failure: 0 assignments */
  if (swscanf(L"abc", L"%d", &a) != 0) return 9;
  /* literal characters must match */
  if (swscanf(L"ab12", L"ab%d", &a) != 1 || a != 12) return 10;
  return 0;
}
