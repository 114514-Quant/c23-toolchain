// FEATURES: libc.limits.CHAR_BIT libc.limits.CHAR_MIN libc.limits.CHAR_MAX libc.limits.SCHAR_MIN libc.limits.UCHAR_MAX lang.type.char-signed
// MODE: run
#include <limits.h>

int main(void) {
  if (CHAR_BIT != 8) return 1;
  if (SCHAR_MIN != -128) return 2;
  if (SCHAR_MAX != 127) return 3;
  if (UCHAR_MAX != 255) return 4;
  /* char is signed on this target. */
  if (CHAR_MIN != SCHAR_MIN) return 5;
  if (CHAR_MAX != SCHAR_MAX) return 6;
  if ((char)-1 >= 0) return 7;
  /* sizeof agrees with CHAR_BIT. */
  if (sizeof(char) * CHAR_BIT != 8) return 8;
  if (sizeof(int) * CHAR_BIT != 32) return 9;
  /* MB_LEN_MAX: at least the 4 bytes a UTF-8 sequence needs. */
  if (MB_LEN_MAX < 4) return 10;
  return 0;
}
