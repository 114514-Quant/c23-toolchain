// FEATURES: libc.wchar.wmemcmp libc.wchar.wmemcpy
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  const wchar_t a[4] = L"abc";
  const wchar_t b[4] = L"abd";
  if (wmemcmp(a, b, 2) != 0) return 1;
  if (wmemcmp(a, b, 3) >= 0) return 2;
  if (wmemcmp(a, a, 3) != 0) return 3;
  /* wmemcpy returns destination and copies exactly n wide characters */
  wchar_t dst[4] = {0, 0, 0, 0};
  wchar_t *r = wmemcpy(dst, a, 3);
  if (r != dst) return 4;
  if (dst[0] != L'a' || dst[1] != L'b' || dst[2] != L'c') return 5;
  if (dst[3] != 0) return 6;
  return 0;
}
