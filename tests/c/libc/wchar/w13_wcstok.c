// FEATURES: libc.wchar.wcstok libc.wchar.wcslen
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  wchar_t buf[32];
  wchar_t *save = NULL;
  wchar_t *t;

  wcscpy(buf, L"one,two,,three");
  t = wcstok(buf, L",", &save);
  if (t == NULL || wcscmp(t, L"one") != 0) return 1;
  t = wcstok(NULL, L",", &save);
  if (t == NULL || wcscmp(t, L"two") != 0) return 2;
  t = wcstok(NULL, L",", &save);
  if (t == NULL || wcscmp(t, L"three") != 0) return 3;
  t = wcstok(NULL, L",", &save);
  if (t != NULL) return 4; /* no more tokens */

  /* leading delimiters are skipped */
  wcscpy(buf, L"..a.b..");
  t = wcstok(buf, L".", &save);
  if (t == NULL || wcscmp(t, L"a") != 0) return 5;
  t = wcstok(NULL, L".", &save);
  if (t == NULL || wcscmp(t, L"b") != 0) return 6;
  t = wcstok(NULL, L".", &save);
  if (t != NULL) return 7;

  /* a string with only delimiters yields no tokens */
  wcscpy(buf, L",,,");
  if (wcstok(buf, L",", &save) != NULL) return 8;
  /* an empty string yields no tokens */
  wcscpy(buf, L"");
  if (wcstok(buf, L",", &save) != NULL) return 9;
  return 0;
}
