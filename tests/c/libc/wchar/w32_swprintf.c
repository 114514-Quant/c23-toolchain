// FEATURES: libc.wchar.swprintf
// MODE: run
// EXIT: 0
// ORACLE: any
// swprintf basic formatting
#include <wchar.h>
int main(void) {
  wchar_t buf[64];
  int n;
  /* %d */
  n = swprintf(buf, 64, L"n=%d", 42);
  if (n != 4) return 1;
  if (wcscmp(buf, L"n=42") != 0) return 2;
  /* negative numbers */
  n = swprintf(buf, 64, L"%d", -17);
  if (n != 3 || wcscmp(buf, L"-17") != 0) return 3;
  /* %ls wide string */
  n = swprintf(buf, 64, L"[%ls]", L"ab");
  if (n != 4 || wcscmp(buf, L"[ab]") != 0) return 4;
  /* %s narrow string */
  n = swprintf(buf, 64, L"[%s]", "ab");
  if (n != 4 || wcscmp(buf, L"[ab]") != 0) return 5;
  /* %c wide character */
  n = swprintf(buf, 64, L"%c", (wint_t)'Z');
  if (n != 1 || buf[0] != L'Z') return 6;
  /* %% */
  n = swprintf(buf, 64, L"100%%");
  if (n != 4 || wcscmp(buf, L"100%") != 0) return 7;
  /* width and zero padding */
  n = swprintf(buf, 64, L"%5d", 42);
  if (n != 5 || wcscmp(buf, L"   42") != 0) return 8;
  n = swprintf(buf, 64, L"%05d", 42);
  if (n != 5 || wcscmp(buf, L"00042") != 0) return 9;
  n = swprintf(buf, 64, L"%-5x|", 0xabc);
  if (n != 6 || wcscmp(buf, L"abc  |") != 0) return 10;
  /* %u and %x */
  n = swprintf(buf, 64, L"%u %x", 4000000000u, 0xbeef);
  if (n != 15 || wcscmp(buf, L"4000000000 beef") != 0) return 11;
  return 0;
}
