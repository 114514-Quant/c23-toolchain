// FEATURES: libc.wchar.wcsrtombs
// MODE: run
// EXIT: 0
// ORACLE: any
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char dst[16];
  const wchar_t *src = L"hi";
  size_t r = wcsrtombs(dst, &src, 16, &ps);
  if (r != 2 || strcmp(dst, "hi") != 0) return 1;
  if (src != NULL) return 2;
  src = L"A\xA3"; /* A + U+00A3 -> "A" + C2 A3 */
  r = wcsrtombs(dst, &src, 16, &ps);
  if (r != 3) return 3;
  if ((unsigned char)dst[0] != 'A' || (unsigned char)dst[1] != 0xC2 ||
      (unsigned char)dst[2] != 0xA3) return 4;
  if (src != NULL) return 5;
  src = L"";
  r = wcsrtombs(dst, &src, 16, &ps);
  if (r != 0 || dst[0] != '\0') return 6;
  printf("ok\n");
  return 0;
}
