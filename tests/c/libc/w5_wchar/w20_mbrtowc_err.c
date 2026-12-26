// FEATURES: libc.wchar.mbrtowc libc.errno.EILSEQ
// MODE: run
// EXIT: 0
// ORACLE: any
#include <errno.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  wchar_t wc;
  /* lone continuation byte */
  if (mbrtowc(&wc, "\x80", 1, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  if (!mbsinit(&ps)) return 3; /* state was reset */
  /* invalid continuation after a lead byte */
  if (mbrtowc(&wc, "\xE2\x28", 2, &ps) != (size_t)-1) return 4;
  if (!mbsinit(&ps)) return 5;
  /* 0xFF can never start a sequence */
  if (mbrtowc(&wc, "\xFF", 1, &ps) != (size_t)-1) return 6;
  /* overlong encoding of U+002F */
  if (mbrtowc(&wc, "\xC0\xAF", 2, &ps) != (size_t)-1) return 7;
  printf("ok\n");
  return 0;
}
