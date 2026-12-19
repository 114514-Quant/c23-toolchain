// FEATURES: libc.wchar.wcstol libc.wchar.wcstoul
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t *end;
  const wchar_t *s;
  /* base 10 */
  s = L"123";
  if (wcstol(s, &end, 10) != 123L) return 1;
  if (end != s + 3) return 2;
  s = L"  -456";
  if (wcstol(s, &end, 10) != -456L) return 3;
  if (end != s + 6) return 4;
  /* base 16 */
  s = L"0x1f";
  if (wcstol(s, &end, 16) != 31L) return 5;
  if (end != s + 4) return 6;
  if (wcstol(L"ff", &end, 16) != 255L) return 7;
  /* base 0: auto-detect */
  if (wcstol(L"010", &end, 0) != 8L) return 8;
  if (wcstol(L"0x10", &end, 0) != 16L) return 9;
  if (wcstol(L"10", &end, 0) != 10L) return 10;
  /* no digits: 0, endptr = nptr */
  s = L"xyz";
  if (wcstol(s, &end, 10) != 0L) return 11;
  if (end != s) return 12;
  /* trailing junk is not consumed */
  s = L"12ab";
  if (wcstol(s, &end, 10) != 12L) return 13;
  if (end != s + 2) return 14;
  /* unsigned */
  if (wcstoul(L"4294967295", &end, 10) != 4294967295UL) return 15;
  if (wcstoul(L"-1", &end, 10) != 18446744073709551615UL) return 16;
  return 0;
}
