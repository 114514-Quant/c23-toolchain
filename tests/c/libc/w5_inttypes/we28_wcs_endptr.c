// FEATURES: libc.inttypes.wcstoimax libc.inttypes.wcstoumax
// MODE: run
// EXIT: 0
// C23 7.8.1.6-7: wide endptr semantics - no conversion leaves *endptr at nptr.
#include <inttypes.h>
#include <wchar.h>
#include <stdio.h>
int main(void) {
  const wchar_t *s;
  wchar_t *e;
  s = L"abc";
  { intmax_t r_ = wcstoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, e == s); }
  { uintmax_t r_ = wcstoumax(s, &e, 10); printf("%" PRIuMAX " %d\n", r_, e == s); }
  s = L"  55";
  { intmax_t r_ = wcstoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, *e == 0); }
  return 0;
}
