// FEATURES: libc.wchar.wint_t libc.wchar.WEOF libc.wchar.WCHAR_MAX libc.wchar.WCHAR_MIN
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

int main(void) {
  /* wchar_t is int on this target (UTF-32 code units, signed). */
  if (sizeof(wchar_t) != sizeof(int)) return 1;
  if (WCHAR_MIN != -2147483647 - 1) return 2;
  if (WCHAR_MAX != 2147483647) return 3;
  /* wint_t can hold every wchar_t plus WEOF. */
  if (sizeof(wint_t) < sizeof(wchar_t)) return 4;
  wint_t we = WEOF;
  if (we != (wint_t)0xffffffffu) return 5;
  if (we == (wint_t)L'a') return 6;
  /* a plain wide character converts to wint_t without becoming WEOF */
  wint_t wa = (wint_t)L'a';
  if (wa != (wint_t)0x61u) return 7;
  if (wa == WEOF) return 8;
  return 0;
}
