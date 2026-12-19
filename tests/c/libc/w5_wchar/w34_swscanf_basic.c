// FEATURES: libc.wchar.swscanf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  int n = 0;
  wchar_t s[16];
  if (swscanf(L"42 abc", L"%d %ls", &n, s) != 2) return 1;
  if (n != 42) return 2;
  if (wcscmp(s, L"abc") != 0) return 3;
  int a, b;
  if (swscanf(L"7,13", L"%d,%d", &a, &b) != 2) return 4;
  if (a != 7 || b != 13) return 5;
  /* input failure: EOF */
  if (swscanf(L"", L"%d", &a) != EOF) return 6;
  printf("ok\n");
  return 0;
}
