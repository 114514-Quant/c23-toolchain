// FEATURES: libc.wchar.wcspbrk
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"hello";
  printf("%d\n", (int)(wcspbrk(s, L"le") - s));
  printf("%d\n", wcspbrk(s, L"xyz") == NULL);
  printf("%d\n", (int)(wcspbrk(s, L"o") - s));
  printf("%d\n", (int)(wcspbrk(s, L"h") - s));
  return 0;
}
