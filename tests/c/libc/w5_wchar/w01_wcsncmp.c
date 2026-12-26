// FEATURES: libc.wchar.wcsncmp
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  int a = wcsncmp(L"abcdef", L"abcdeg", 6);
  printf("%d\n", (a > 0) - (a < 0));
  printf("%d\n", wcsncmp(L"abcdef", L"abcdeg", 5) == 0);
  printf("%d\n", wcsncmp(L"abc", L"abcdef", 3) == 0);
  a = wcsncmp(L"abc", L"abcdef", 4);
  printf("%d\n", (a > 0) - (a < 0));
  a = wcsncmp(L"xyz", L"abc", 2);
  printf("%d\n", (a > 0) - (a < 0));
  printf("%d\n", wcsncmp(L"abc", L"abc", 0) == 0);
  return 0;
}
