// FEATURES: libc.wchar.wcsrtombs
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  char dst[8];
  const wchar_t *src = L"abcdef";
  /* only 4 bytes fit: stop before 'e', *src points at the rest */
  size_t r = wcsrtombs(dst, &src, 4, &ps);
  if (r != 4) return 1;
  if (src == NULL || src[0] != L'e') return 2;
  /* resume: the rest fits, including the terminator */
  r = wcsrtombs(dst, &src, 8, &ps);
  if (r != 2 || strcmp(dst, "ef") != 0) return 3;
  if (src != NULL) return 4;
  /* the terminator itself does not fit: stop at the null wide character */
  src = L"abc";
  r = wcsrtombs(dst, &src, 3, &ps);
  if (r != 3) return 5;
  if (src == NULL || src[0] != L'\0') return 6;
  printf("ok\n");
  return 0;
}
