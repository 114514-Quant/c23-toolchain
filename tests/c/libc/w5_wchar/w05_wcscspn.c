// FEATURES: libc.wchar.wcscspn
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  printf("%zu\n", wcscspn(L"hello", L"l"));
  printf("%zu\n", wcscspn(L"hello", L"xyz"));
  printf("%zu\n", wcscspn(L"hello", L"he"));
  printf("%zu\n", wcscspn(L"hello", L"ol"));
  printf("%zu\n", wcscspn(L"", L"a"));
  return 0;
}
