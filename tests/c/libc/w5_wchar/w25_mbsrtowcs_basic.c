// FEATURES: libc.wchar.mbsrtowcs
// MODE: run
// EXIT: 0
// ORACLE: any
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  wchar_t dst[16];
  const char *src = "A\xC3\xA9"; /* "A" + U+00E9 */
  size_t r = mbsrtowcs(dst, &src, 16, &ps);
  if (r != 2 || dst[0] != L'A' || dst[1] != 0xE9) return 1;
  if (src != NULL) return 2; /* completed: *src set to NULL */
  src = "hi";
  r = mbsrtowcs(dst, &src, 16, &ps);
  if (r != 2 || dst[0] != L'h' || dst[1] != L'i') return 3;
  src = "a\0b";
  r = mbsrtowcs(dst, &src, 16, &ps);
  if (r != 1 || dst[0] != L'a') return 4; /* stops at the embedded null */
  if (src != NULL) return 5;
  printf("ok\n");
  return 0;
}
