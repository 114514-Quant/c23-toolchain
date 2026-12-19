// FEATURES: libc.wchar.wmemcmp
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  int a = wmemcmp(L"abc", L"abd", 3);
  printf("%d\n", (a > 0) - (a < 0));
  printf("%d\n", wmemcmp(L"abc", L"abd", 2) == 0);
  a = wmemcmp(L"b", L"a", 1);
  printf("%d\n", (a > 0) - (a < 0));
  printf("%d\n", wmemcmp(L"abc", L"abc", 3) == 0);
  printf("%d\n", wmemcmp(L"", L"", 0) == 0);
  return 0;
}
