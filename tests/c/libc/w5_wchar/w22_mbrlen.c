// FEATURES: libc.wchar.mbrlen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  if (mbrlen("A", 1, &ps) != 1) return 1;
  if (mbrlen("\xE2\x82", 2, &ps) != (size_t)-2) return 2;
  if (mbrlen("\xAC", 1, &ps) != 1) return 3;
  if (mbrlen(NULL, 0, &ps) != 0) return 4; /* reset */
  if (mbrlen("B", 1, NULL) != 1) return 5; /* ps == NULL is allowed */
  printf("ok\n");
  return 0;
}
