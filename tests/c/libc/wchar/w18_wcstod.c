// FEATURES: libc.wchar.wcstod
// MODE: run
// EXIT: 0
// ORACLE: any
/* wcstod: decimal and exponent forms, endptr, inf/nan (float comparisons only) */
#include <wchar.h>

int main(void) {
  wchar_t *end;
  const wchar_t *s;
  double d;

  s = L"1.5";
  d = wcstod(s, &end);
  if (d != 1.5) return 1;
  if (end != s + 3) return 2;

  s = L"  2.5e2rest";
  d = wcstod(s, &end);
  if (d != 250.0) return 3;
  if (end != s + 7) return 4;

  if (wcstod(L"-0.25", &end) != -0.25) return 5;
  if (wcstod(L"3", &end) != 3.0) return 6;
  if (wcstod(L".5", &end) != 0.5) return 7;
  if (wcstod(L"5.", &end) != 5.0) return 8;
  if (wcstod(L"1e-3", &end) != 0.001) return 9;

  /* no conversion */
  s = L"abc";
  if (wcstod(s, &end) != 0.0) return 10;
  if (end != s) return 11;

  /* infinity */
  d = wcstod(L"inf", &end);
  if (!(d > 1.0e308)) return 12;
  d = wcstod(L"-INFINITY", &end);
  if (!(d < -1.0e308)) return 13;

  /* float / long double variants */
  if (wcstof(L"0.75", &end) != 0.75f) return 14;
  if (wcstold(L"0.75", &end) != 0.75L) return 15;
  if (wcstof(L"1e10", &end) != 1e10f) return 16;
  return 0;
}
