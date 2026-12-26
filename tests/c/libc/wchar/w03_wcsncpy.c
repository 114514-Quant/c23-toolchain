// FEATURES: libc.wchar.wcsncpy libc.wchar.wcslen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t dst[16];
  /* exact copy */
  wcsncpy(dst, L"abc", 3);
  if (dst[0] != L'a' || dst[1] != L'b' || dst[2] != L'c') return 1;
  /* n larger than source: rest is zero-filled */
  wchar_t dst2[8] = {L'x', L'x', L'x', L'x', L'x', L'x', L'x', L'x'};
  wcsncpy(dst2, L"ab", 5);
  if (dst2[0] != L'a' || dst2[1] != L'b') return 2;
  if (dst2[2] != 0 || dst2[3] != 0 || dst2[4] != 0) return 3;
  if (dst2[5] != L'x') return 4; /* beyond n untouched */
  /* n smaller than source: no null terminator added */
  wchar_t dst3[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  wcsncpy(dst3, L"abcdef", 3);
  if (dst3[0] != L'a' || dst3[1] != L'b' || dst3[2] != L'c') return 5;
  if (dst3[3] != 0) return 6; /* untouched by the copy itself */
  return 0;
}
