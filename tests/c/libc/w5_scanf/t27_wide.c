// FEATURES: libc.stdio.sscanf libc.wchar.swscanf
/* swscanf: wide-string variants (C23 7.31.2.2 via <wchar.h>) */
#include <stdio.h>
#include <wchar.h>
int main(void) {
  int a = 0;
  wchar_t ws[16];
  wchar_t wc = 0;
  if (swscanf(L"42", L"%d", &a) != 1 || a != 42) return 1;
  if (swscanf(L"  hello ", L"%ls", ws) != 1 || ws[0] != L'h' || ws[5] != 0) return 2;
  if (swscanf(L"abcd", L"%l[a-c]", ws) != 1 || ws[0] != L'a' || ws[3] != 0) return 3;
  if (swscanf(L"xy", L"%lc", &wc) != 1 || wc != L'x') return 4;
  if (swscanf(L"-7", L"%d", &a) != 1 || a != -7) return 5;
  return 0;
}
