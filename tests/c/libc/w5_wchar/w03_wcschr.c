// FEATURES: libc.wchar.wcschr
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"hello";
  printf("%d\n", (int)(wcschr(s, L'e') - s));
  printf("%d\n", (int)(wcschr(s, L'l') - s));
  printf("%d\n", (int)(wcschr(s, L'\0') - s));
  printf("%d\n", wcschr(s, L'x') == NULL);
  return 0;
}
