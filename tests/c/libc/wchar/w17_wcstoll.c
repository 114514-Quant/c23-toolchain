// FEATURES: libc.wchar.wcstoll libc.wchar.wcstoull
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t *end;
  /* 64-bit range */
  if (wcstoll(L"9223372036854775807", &end, 10) != 9223372036854775807LL) return 1;
  if (wcstoll(L"-9223372036854775808", &end, 10) != -9223372036854775807LL - 1) return 2;
  if (wcstoull(L"18446744073709551615", &end, 10) != 18446744073709551615ULL) return 3;
  /* overflow clamps to the limits */
  if (wcstoll(L"99999999999999999999", &end, 10) != 9223372036854775807LL) return 4;
  if (wcstoll(L"-99999999999999999999", &end, 10) != -9223372036854775807LL - 1) return 5;
  if (wcstoull(L"-5", &end, 10) != 18446744073709551611ULL) return 6;
  /* bases 2 and 36 */
  if (wcstoll(L"1010", &end, 2) != 10LL) return 7;
  if (wcstoull(L"zz", &end, 36) != 1295ULL) return 8;
  /* empty parse */
  if (wcstoll(L"", &end, 10) != 0LL) return 9;
  return 0;
}
