// FEATURES: libc.wchar.mbsrtowcs
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  wchar_t dst[8];
  const char *src = "abcdef";
  size_t r = mbsrtowcs(dst, &src, 3, &ps);
  if (r != 3) return 1;
  if (src == NULL || strcmp(src, "def") != 0) return 2; /* rest of input */
  /* the conversion can be resumed from *src */
  r = mbsrtowcs(dst, &src, 8, &ps);
  if (r != 3 || wcscmp(dst, L"def") != 0) return 3;
  if (src != NULL) return 4;
  /* len == 0: nothing is converted */
  src = "abc";
  r = mbsrtowcs(dst, &src, 0, &ps);
  if (r != 0 || src == NULL || strcmp(src, "abc") != 0) return 5;
  printf("ok\n");
  return 0;
}
