// FEATURES: libc.wchar.wcsrchr
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"hello";
  printf("%d\n", (int)(wcsrchr(s, L'l') - s));
  printf("%d\n", wcsrchr(s, L'z') == NULL);
  printf("%d\n", (int)(wcsrchr(s, L'o') - s));
  printf("%d\n", (int)(wcsrchr(s, L'h') - s));
  printf("%d\n", (int)(wcsrchr(s, L'\0') - s));
  return 0;
}
