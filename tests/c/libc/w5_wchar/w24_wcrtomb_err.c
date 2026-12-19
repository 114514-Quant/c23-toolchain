// FEATURES: libc.wchar.wcrtomb libc.errno.EILSEQ
// MODE: run
// EXIT: 0
// ORACLE: any
#include <errno.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  errno = 0;
  if (wcrtomb(buf, 0xD800, &ps) != (size_t)-1) return 1; /* surrogate */
  if (errno != EILSEQ) return 2;
  errno = 0;
  if (wcrtomb(buf, 0x110000, &ps) != (size_t)-1) return 3; /* out of range */
  if (errno != EILSEQ) return 4;
  /* the converter still works after an error */
  if (wcrtomb(buf, L'A', &ps) != 1) return 5;
  printf("ok\n");
  return 0;
}
