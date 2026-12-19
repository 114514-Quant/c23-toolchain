// FEATURES: libc.inttypes.wcstoumax
// MODE: run
// EXIT: 0
// C23 7.8.1.7: wcstoumax converts wide text to uintmax_t.
#include <inttypes.h>
#include <wchar.h>
#include <stdio.h>
int main(void) {
  uintmax_t v;
  wchar_t *e;
  v = wcstoumax(L"42", &e, 10);
  printf("%" PRIuMAX " %d\n", v, (int)*e);
  v = wcstoumax(L"18446744073709551615", &e, 10);
  printf("%" PRIuMAX "\n", v);
  v = wcstoumax(L"-7", &e, 10);
  printf("%" PRIuMAX "\n", v);
  return 0;
}
