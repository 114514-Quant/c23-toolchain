// FEATURES: libc.wchar.wcsrtombs
// MODE: run
// EXIT: 0
// ORACLE: any
/* dst == NULL: wcsrtombs returns the number of bytes needed (excluding the
 * terminator) and must not modify *src (C23 7.31.6.4.5). */
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  const wchar_t *src = L"hello";
  const void *src0 = src;
  size_t r = wcsrtombs(NULL, &src, 0, &ps);
  if (r != 5) return 1;
  if ((const void *)src != src0) return 2; /* *src unchanged */
  src = L"\x20AC";
  src0 = src;
  r = wcsrtombs(NULL, &src, 0, &ps);
  if (r != 3) return 3;
  if ((const void *)src != src0) return 4;
  src = L"";
  src0 = src;
  r = wcsrtombs(NULL, &src, 0, &ps);
  if (r != 0) return 5;
  if ((const void *)src != src0) return 6;
  printf("ok\n");
  return 0;
}
