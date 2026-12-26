// FEATURES: libc.wchar.mbsrtowcs
// MODE: run
// EXIT: 0
// ORACLE: any
/* dst == NULL: mbsrtowcs returns the number of wide characters the string
 * would need (excluding the terminator) and must not modify *src
 * (C23 7.31.6.4.4). */
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  const char *src = "hello";
  const void *src0 = src;
  size_t r = mbsrtowcs(NULL, &src, 0, &ps);
  if (r != 5) return 1;
  if ((const void *)src != src0) return 2; /* *src unchanged */
  src = "\xE2\x82\xAC";
  src0 = src;
  r = mbsrtowcs(NULL, &src, 0, &ps);
  if (r != 1) return 3;
  if ((const void *)src != src0) return 4;
  src = "";
  src0 = src;
  r = mbsrtowcs(NULL, &src, 0, &ps);
  if (r != 0) return 5;
  if ((const void *)src != src0) return 6;
  printf("ok\n");
  return 0;
}
