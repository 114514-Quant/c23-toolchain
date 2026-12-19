// FEATURES: libc.wchar.mbsrtowcs libc.errno.EILSEQ
// MODE: run
// EXIT: 0
// ORACLE: any
#include <errno.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  wchar_t dst[8];
  const char *src = "\xFF";
  errno = 0;
  if (mbsrtowcs(dst, &src, 8, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  /* a truncated trailing sequence is an encoding error too */
  src = "\xE2\x82";
  if (mbsrtowcs(dst, &src, 8, &ps) != (size_t)-1) return 3;
  printf("ok\n");
  return 0;
}
