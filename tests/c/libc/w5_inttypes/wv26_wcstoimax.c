// FEATURES: libc.inttypes.wcstoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.6: wcstoimax is strtoimax over wide (UTF-32 wchar_t) text.
#include <inttypes.h>
#include <wchar.h>
#include <stdio.h>
int main(void) {
  wchar_t *e;
  intmax_t v;
  v = wcstoimax(L"  -123xyz", &e, 10);
  printf("%" PRIdMAX " %d\n", v, (int)*e);
  v = wcstoimax(L"0x1f", &e, 16);
  printf("%" PRIdMAX " %d\n", v, (int)*e);
  v = wcstoimax(L"+99", &e, 10);
  printf("%" PRIdMAX " %d\n", v, (int)*e);
  return 0;
}
