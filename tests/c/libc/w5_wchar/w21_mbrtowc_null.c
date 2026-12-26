// FEATURES: libc.wchar.mbrtowc libc.wchar.mbsinit
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  wchar_t wc = L'x';
  /* s == NULL: reset request, returns 0 */
  if (mbrtowc(&wc, NULL, 0, &ps) != 0) return 1;
  if (!mbsinit(&ps)) return 2;
  /* the empty string: the null character, 0 bytes consumed */
  if (mbrtowc(&wc, "", 1, &ps) != 0) return 3;
  if (wc != 0) return 4;
  /* a null pwc is allowed: the character is consumed */
  if (mbrtowc(NULL, "Q", 1, &ps) != 1) return 5;
  /* n == 0 with s != NULL: incomplete */
  if (mbrtowc(&wc, "A", 0, &ps) != (size_t)-2) return 6;
  printf("ok\n");
  return 0;
}
