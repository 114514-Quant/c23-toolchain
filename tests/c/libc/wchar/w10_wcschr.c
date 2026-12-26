// FEATURES: libc.wchar.wcschr libc.wchar.wcsrchr
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  const wchar_t *s = L"abcabc";
  if (wcschr(s, L'a') != s) return 1;
  if (wcschr(s, L'b') != s + 1) return 2;
  if (wcschr(s, L'c') != s + 2) return 3;
  if (wcschr(s, L'x') != NULL) return 4;
  /* the terminating null character is findable */
  if (wcschr(s, L'\0') != s + 6) return 5;
  /* wcsrchr finds the last occurrence */
  if (wcsrchr(s, L'a') != s + 3) return 6;
  if (wcsrchr(s, L'b') != s + 4) return 7;
  if (wcsrchr(s, L'x') != NULL) return 8;
  if (wcsrchr(s, L'\0') != s + 6) return 9;
  return 0;
}
