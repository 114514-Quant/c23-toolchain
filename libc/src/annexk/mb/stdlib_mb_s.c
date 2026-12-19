/* stdlib_mb_s.c -- C23 Annex K multibyte/wide string conversions of
 * <stdlib.h> (K.3.6.4.1 wctomb_s, K.3.6.5.1 mbstowcs_s,
 * K.3.6.5.2 wcstombs_s).
 *
 * The string forms start from the initial shift state, so they wrap the
 * restartable _s implementations (libc/src/annexk/wchar_io/mbconv_s.c)
 * with a fresh conversion state.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "../../wchar/utf8.h"

/* ---- wctomb_s (K.3.6.4.1) ------------------------------------------------ */

errno_t wctomb_s(int *restrict status, char *restrict s, rsize_t smax,
                 wchar_t wc) {
  unsigned char buf[4];
  int nb;

  if (status == NULL || (s == NULL ? smax != 0 : (smax == 0 || smax > RSIZE_MAX))) {
    if (s != NULL && smax > 0 && smax <= RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("wctomb_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  if (s == NULL) {
    /* UTF-8 has no state-dependent encodings */
    *status = 0;
    return 0;
  }
  if (wc == L'\0') {
    s[0] = '\0';
    *status = 1;
    return 0;
  }
  nb = utf8_put((char *)buf, (unsigned)wc);
  if (nb == 0 || !utf8_scalar((unsigned)wc)) {
    *status = -1; /* wc does not correspond to a valid multibyte character */
    return (errno_t)EILSEQ;
  }
  if ((size_t)nb > (size_t)smax) {
    __c23_constraint_violation("wctomb_s: buffer too small", NULL, EINVAL);
    return EINVAL;
  }
  memcpy(s, buf, (size_t)nb);
  *status = nb;
  return 0;
}

/* ---- mbstowcs_s (K.3.6.5.1) ---------------------------------------------- */

errno_t mbstowcs_s(size_t *restrict retval, wchar_t *restrict dst,
                   rsize_t dstmax, const char *restrict src, rsize_t len) {
  mbstate_t st;
  const char *p = src;

  if (retval == NULL || src == NULL) {
    if (retval != NULL)
      *retval = (size_t)-1;
    if (dst != NULL && dstmax > 0 && dstmax < RSIZE_MAX)
      dst[0] = 0;
    __c23_constraint_violation("mbstowcs_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  memset(&st, 0, sizeof st); /* initial shift state */
  return mbsrtowcs_s(retval, dst, dstmax, &p, len, &st);
}

/* ---- wcstombs_s (K.3.6.5.2) ---------------------------------------------- */

errno_t wcstombs_s(size_t *restrict retval, char *restrict dst,
                   rsize_t dstmax, const wchar_t *restrict src, rsize_t len) {
  mbstate_t st;
  const wchar_t *p = src;

  if (retval == NULL || src == NULL) {
    if (dst != NULL && dstmax > 0 && dstmax < RSIZE_MAX)
      dst[0] = '\0';
    __c23_constraint_violation("wcstombs_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  memset(&st, 0, sizeof st); /* initial shift state */
  return wcsrtombs_s(retval, dst, dstmax, &p, len, &st);
}
