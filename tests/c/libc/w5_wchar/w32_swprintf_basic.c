// FEATURES: libc.wchar.swprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t buf[32];
  int r = swprintf(buf, 32, L"%d %s %c", 42, "ok", L'x');
  if (r != 7) return 1;
  if (wcscmp(buf, L"42 ok x") != 0) return 2;
  r = swprintf(buf, 32, L"%ls!", L"hi");
  if (r != 3 || wcscmp(buf, L"hi!") != 0) return 3;
  /* empty output */
  r = swprintf(buf, 32, L"");
  if (r != 0 || buf[0] != 0) return 4;
  printf("ok\n");
  return 0;
}
