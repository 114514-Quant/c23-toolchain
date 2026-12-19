// FEATURES: libc.wchar.wmemmove libc.wchar.wmemcmp
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  /* overlapping forward: copy towards higher addresses */
  wchar_t a[8] = L"abcdefg";
  wchar_t *r = wmemmove(a + 2, a, 5);
  if (r != a + 2) return 1;
  if (wmemcmp(a, L"ababcde", 7) != 0) return 2;
  /* overlapping backward: copy towards lower addresses */
  wchar_t b[8] = L"abcdefg";
  wmemmove(b, b + 2, 5);
  if (wmemcmp(b, L"cdefgfg", 7) != 0) return 3;
  /* non-overlapping behaves like memcpy */
  wchar_t c[8] = L"abcdefg";
  wmemmove(c + 1, c + 5, 2);
  if (wmemcmp(c, L"afgdefg", 7) != 0) return 4;
  return 0;
}
