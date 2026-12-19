// FEATURES: libc.wchar.mbrtowc libc.wchar.mbsinit
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  mbstate_t ps = {0};
  wchar_t wc;
  size_t r;

  /* single-byte characters */
  r = mbrtowc(&wc, "A", 1, &ps);
  if (r != 1 || wc != L'A') return 1;
  if (!mbsinit(&ps)) return 2;

  r = mbrtowc(&wc, "z", 1, &ps);
  if (r != 1 || wc != L'z') return 3;

  /* the null character: returns 0 and resets the state */
  r = mbrtowc(&wc, "\0", 1, &ps);
  if (r != 0) return 4;
  if (!mbsinit(&ps)) return 5;


  /* null s with initial state: 0 */
  r = mbrtowc(NULL, NULL, 0, &ps);
  if (r != 0) return 8;

  /* a null destination is allowed: the character is consumed */
  r = mbrtowc(NULL, "Q", 1, &ps);
  if (r != 1) return 9;
  if (!mbsinit(&ps)) return 10;
  return 0;
}
