// FEATURES: libc.wchar.swscanf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t s[16], c[2];
  int n;
  /* %lsc reads wide characters up to whitespace */
  if (swscanf(L"  hello   world", L"%ls", s) != 1) return 1;
  if (wcscmp(s, L"hello") != 0) return 2;
  /* width limits the read */
  if (swscanf(L"abcdef", L"%3ls", s) != 1) return 3;
  if (wcscmp(s, L"abc") != 0) return 4;
  /* %lc reads a single wide character, including whitespace */
  if (swscanf(L" x", L"%lc", c) != 1) return 5;
  if (c[0] != L' ') return 6;
  /* a literal character in the format must match */
  if (swscanf(L"x=5", L"x=%d", &n) != 1) return 7;
  if (n != 5) return 8;
  printf("ok\n");
  return 0;
}
