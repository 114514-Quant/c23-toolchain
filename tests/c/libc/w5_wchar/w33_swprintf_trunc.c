// FEATURES: libc.wchar.swprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t buf[8];
  /* truncation: n-1 wide characters plus the terminator, negative return */
  int r = swprintf(buf, 4, L"abcdef");
  if (r >= 0) return 1;
  if (buf[0] != L'a' || buf[1] != L'b' || buf[2] != L'c' || buf[3] != 0) return 2;
  /* n == 0: nothing is written, still negative */
  r = swprintf(buf, 0, L"abcdef");
  if (r >= 0) return 3;
  /* exactly fits: n-1 characters plus terminator, return n-1 */
  r = swprintf(buf, 4, L"abc");
  if (r != 3 || wcscmp(buf, L"abc") != 0) return 4;
  printf("ok\n");
  return 0;
}
