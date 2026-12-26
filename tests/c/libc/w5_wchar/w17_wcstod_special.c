// FEATURES: libc.wchar.wcstod libc.wchar.wcstof libc.wchar.wcstold
// MODE: run
// EXIT: 0
// ORACLE: any
#include <math.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  wchar_t *e;
  const wchar_t *s = L"inf";
  double d = wcstod(s, &e);
  printf("%d %d\n", isinf(d) && d > 0, (int)(e - s));
  s = L"-INFINITY";
  d = wcstod(s, &e);
  printf("%d %d\n", isinf(d) && d < 0, (int)(e - s));
  s = L"nan";
  d = wcstod(s, &e);
  printf("%d %d\n", isnan(d), (int)(e - s));
  s = L"1.5";
  printf("%d\n", wcstof(s, &e) == 1.5f);
  s = L"2.5";
  printf("%d\n", wcstold(s, &e) == 2.5L);
  return 0;
}
