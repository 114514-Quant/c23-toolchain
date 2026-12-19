// FEATURES: libc.wchar.wmemchr
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  const wchar_t *s = L"hello";
  printf("%d\n", (int)(wmemchr(s, L'l', 5) - s));
  printf("%d\n", wmemchr(s, L'o', 3) == NULL);
  printf("%d\n", wmemchr(s, L'h', 0) == NULL);
  printf("%d\n", (int)(wmemchr(s, L'o', 5) - s));
  return 0;
}
