// FEATURES: libc.stddef.wchar_t lang.type.int-sizes lang.lex.char-prefix
// MODE: run
#include <stddef.h>

int main(void) {
  if (sizeof(wchar_t) != 4) return 1;
  /* wchar_t is int on this target (UTF-32). */
  if (_Generic((wchar_t)0, int: 1, default: 0) != 1) return 2;
  if (L'\0' != 0) return 3;
  if (L'A' != 65) return 4;
  if (L'\u4e2d' != 0x4e2d) return 5;
  wchar_t w = L'x';
  if (w != 120) return 6;
  if (sizeof(L"ab") != 12) return 7; /* 3 wide chars incl. terminator */
  return 0;
}
