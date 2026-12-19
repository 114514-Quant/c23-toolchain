// FEATURES: libc.wchar.mbsrtowcs libc.wchar.wcsrtombs
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stddef.h>
#include <wchar.h>

int main(void) {
  mbstate_t ps = {0};
  wchar_t out[16];
  char in[] = "hello";
  const char *src = in;
  size_t r;

  /* converts the whole string, returns the number of wide characters */
  r = mbsrtowcs(out, &src, 16, &ps);
  if (r != 5) return 1;
  if (src != NULL) return 2; /* fully converted */
  if (out[0] != L'h' || out[1] != L'e' || out[2] != L'l' || out[3] != L'l' ||
      out[4] != L'o' || out[5] != 0) return 3;

  /* limited destination: stops after len characters, src points past them */
  src = in;
  r = mbsrtowcs(out, &src, 2, &ps);
  if (r != 2) return 4;
  if (out[0] != L'h' || out[1] != L'e') return 5;
  if (src != in + 2) return 6; /* 2 bytes consumed */

  /* empty string */
  src = "";
  r = mbsrtowcs(out, &src, 16, &ps);
  if (r != 0 || out[0] != 0) return 7;

  /* wcsrtombs: wide to multibyte */
  const wchar_t wsrc[] = {L'w', L'x', L'y', 0};
  char mbuf[16];
  const wchar_t *w = wsrc;
  r = wcsrtombs(mbuf, &w, 16, &ps);
  if (r != 3) return 8; /* 3 bytes */
  if (w != NULL) return 9;
  if (mbuf[0] != 'w' || mbuf[1] != 'x' || mbuf[2] != 'y' || mbuf[3] != '\0') return 10;

  /* wcsrtombs with a size limit: returns the truncated length, src advanced */
  w = wsrc;
  r = wcsrtombs(mbuf, &w, 2, &ps);
  if (r != 2) return 11;
  if (w != wsrc + 2) return 12; /* stopped after 2 bytes */
  return 0;
}
