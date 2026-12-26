// FEATURES: libc.uchar.char8_t libc.uchar.char16_t libc.uchar.char32_t
// MODE: run
// EXIT: 0
// ORACLE: any
#include <uchar.h>
int main(void) {
  char8_t a = 0;
  char16_t b = 0;
  char32_t c = 0;
  if (sizeof(char8_t) != 1) return 1;
  if (sizeof(char16_t) != 2) return 2;
  if (sizeof(char32_t) != 4) return 3;
  b = 0xd83d; /* surrogate code unit */
  a = 0xff;
  c = 0x10ffff;
  if (b != 0xd83d || a != 0xff || c != 0x10ffff) return 4;
  /* char16_t/char32_t are unsigned */
  b = 0xffff;
  c = 0xffffffffu;
  if (b != 0xffff || c != 0xffffffffu) return 5;
  return 0;
}
