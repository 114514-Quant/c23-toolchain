// FEATURES: libc.wchar.swprintf
// MODE: run
// EXIT: 0
// ORACLE: any
// swprintf truncation and return values
#include <wchar.h>
int main(void) {
  wchar_t buf[8];
  int n;
  /* fits exactly (5 chars + null) */
  n = swprintf(buf, 6, L"hello");
  if (n != 5) return 1;
  /* n or more characters: negative return, buffer not terminated */
  n = swprintf(buf, 4, L"hello");
  if (n >= 0) return 2;
  /* empty output */
  n = swprintf(buf, 8, L"");
  if (n != 0 || buf[0] != 0) return 3;
  return 0;
}
