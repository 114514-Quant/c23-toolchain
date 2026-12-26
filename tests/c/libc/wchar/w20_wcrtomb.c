// FEATURES: libc.wchar.wcrtomb libc.wchar.mbrlen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  size_t r;

  /* single-byte characters */
  r = wcrtomb(buf, L'A', &ps);
  if (r != 1 || buf[0] != 'A') return 1;

  /* the null wide character stores a single null byte and resets the state */
  r = wcrtomb(buf, L'\0', &ps);
  if (r != 1 || buf[0] != '\0') return 2;
  if (!mbsinit(&ps)) return 3;

  /* mbrlen: like mbrtowc with a null destination */
  ps = (mbstate_t){0};
  r = mbrlen("Q", 1, &ps);
  if (r != 1) return 6;
  if (!mbsinit(&ps)) return 7;
  return 0;
}
