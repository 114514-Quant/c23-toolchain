// FEATURES: libc.wchar.wmemset libc.wchar.wmemchr
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t a[8];
  wchar_t *r = wmemset(a, L'z', 6);
  if (r != a) return 1;
  for (int i = 0; i < 6; i++)
    if (a[i] != L'z') return 2;
  /* wmemchr finds the first of n wide characters */
  wchar_t b[6] = L"abcab";
  if (wmemchr(b, L'b', 5) != b + 1) return 3;
  if (wmemchr(b, L'c', 5) != b + 2) return 4;
  if (wmemchr(b, L'x', 5) != NULL) return 5;
  /* a match beyond the first n characters is not found */
  if (wmemchr(b, L'c', 2) != NULL) return 6;
  /* the null character can be searched for */
  if (wmemchr(b, L'\0', 6) != b + 5) return 7;
  return 0;
}
