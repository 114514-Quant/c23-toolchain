// FEATURES: libc.wchar.wmemset
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t buf[8] = L"abcdef";
  wchar_t *r = wmemset(buf, L'x', 3);
  printf("%d %d\n", wcscmp(buf, L"xxxdef") == 0, r == buf);
  wmemset(buf, L'y', 0);
  printf("%d\n", buf[0] == L'x');
  return 0;
}
