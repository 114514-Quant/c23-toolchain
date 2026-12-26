// FEATURES: libc.wchar.mbsrtowcs
// MODE: run
// EXIT: 0
// ORACLE: none
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  wchar_t out[16];
  char in[] = "h\xc3\xa9llo"; /* "héllo" in UTF-8: 6 bytes */
  const char *src = in;
  size_t r;
  r = mbsrtowcs(out, &src, 16, &ps);
  if (r != 5) return 1;
  if (src != 0) return 2;
  if (out[0] != L'h' || out[1] != 0xe9 || out[2] != L'l' || out[3] != L'l' ||
      out[4] != L'o' || out[5] != 0) return 3;
  /* partial conversion: 2 wide chars = 3 bytes */
  ps = (mbstate_t){0};
  src = in;
  r = mbsrtowcs(out, &src, 2, &ps);
  if (r != 2) return 4;
  if (out[0] != L'h' || out[1] != 0xe9) return 5;
  if (src != in + 3) return 6;
  return 0;
}
