// FEATURES: libc.stdio.sscanf libc.wchar.swscanf
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t w[8] = {0};
  wchar_t c = 0;
  /* %ls converts a non-whitespace run into wide characters */
  if (sscanf("ab cd", "%ls", w) != 1) return 1;
  if (w[0] != L'a' || w[1] != L'b' || w[2] != 0) return 2;
  /* %lc reads one wide character */
  if (sscanf("z", "%lc", &c) != 1 || c != L'z') return 3;
  /* %ls stops at whitespace */
  if (sscanf("ab cd", "%ls%ls", w, w) != 2) return 4;
  if (w[0] != L'c' || w[1] != L'd' || w[2] != 0) return 5;
  /* swscanf is the wide counterpart */
  if (swscanf(L"wx yz", L"%ls", w) != 1) return 6;
  if (w[0] != L'w' || w[1] != L'x' || w[2] != 0) return 7;
  return 0;
}
