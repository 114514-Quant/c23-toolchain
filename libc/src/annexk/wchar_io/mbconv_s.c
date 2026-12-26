/* mbconv_s.c -- C23 Annex K restartable multibyte/wide conversions of
 * <wchar.h> (K.3.9.3.1.1 wcrtomb_s, K.3.9.3.2.1 mbsrtowcs_s,
 * K.3.9.3.2.2 wcsrtombs_s).
 *
 * Unlike the plain functions the _s forms take an explicit output size and
 * report the converted count through *retval; an encoding error is not a
 * runtime-constraint violation (no handler call), it only sets *retval to
 * (size_t)-1 and returns EILSEQ.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "../../wchar/utf8.h"

/* ---- wcrtomb_s (K.3.9.3.1.1) --------------------------------------------- */

errno_t wcrtomb_s(size_t *restrict retval, char *restrict s, rsize_t smax,
                  wchar_t wc, mbstate_t *restrict ps) {
  unsigned char buf[4];
  int nb;

  if (retval == NULL || ps == NULL ||
      (s == NULL ? smax != 0 : (smax == 0 || smax > RSIZE_MAX))) {
    if (s != NULL && smax > 0 && smax <= RSIZE_MAX)
      s[0] = '\0';
    if (retval != NULL)
      *retval = (size_t)-1;
    __c23_constraint_violation("wcrtomb_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  if (s == NULL) {
    /* length query: equivalent to converting L'\0' into a buffer larger
     * than MB_CUR_MAX -- one byte, and the state returns to initial */
    ps->__c23_count = 0;
    *retval = 1;
    return 0;
  }
  if (wc == L'\0') {
    s[0] = '\0';
    ps->__c23_count = 0; /* back to the initial conversion state */
    *retval = 1;
    return 0;
  }
  nb = utf8_put((char *)buf, (unsigned)wc);
  if (nb == 0 || !utf8_scalar((unsigned)wc)) {
    *retval = (size_t)-1; /* encoding error, not a constraint violation */
    return EILSEQ;
  }
  if ((size_t)nb > (size_t)smax) {
    s[0] = '\0';
    *retval = (size_t)-1;
    __c23_constraint_violation("wcrtomb_s: buffer too small", NULL, EINVAL);
    return EINVAL;
  }
  memcpy(s, buf, (size_t)nb);
  *retval = (size_t)nb;
  return 0;
}

/* ---- mbsrtowcs_s (K.3.9.3.2.1) ------------------------------------------- */

errno_t mbsrtowcs_s(size_t *restrict retval, wchar_t *restrict dst,
                    rsize_t dstmax, const char **restrict src, rsize_t len,
                    mbstate_t *restrict ps) {
  const char *s;
  size_t n = 0;

  if (retval == NULL || src == NULL || *src == NULL || ps == NULL ||
      (dst == NULL ? dstmax != 0
                   : (dstmax == 0 || dstmax > RSIZE_MAX || len > RSIZE_MAX))) {
    if (retval != NULL)
      *retval = (size_t)-1;
    if (dst != NULL && dstmax > 0 && dstmax < RSIZE_MAX)
      dst[0] = 0;
    __c23_constraint_violation("mbsrtowcs_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  s = *src;
  if (dst == NULL) { /* count only: len is ignored (footnote 453) */
    mbstate_t st = *ps;
    for (;;) {
      wchar_t wc;
      size_t r = mbrtowc(&wc, s, 4, &st);
      if (r == (size_t)-1 || r == (size_t)-2) {
        *retval = (size_t)-1; /* encoding error */
        return EILSEQ;
      }
      if (r == 0)
        break; /* terminating null */
      n++;
      s += r;
    }
    *retval = n;
    return 0;
  }
  for (;;) {
    wchar_t wc;
    size_t r = mbrtowc(&wc, s, 4, ps);
    if (r == (size_t)-1 || r == (size_t)-2) {
      *retval = (size_t)-1; /* encoding error */
      return EILSEQ;
    }
    if (r == 0 || wc == L'\0') { /* terminating null: also stored */
      if (n >= (size_t)dstmax) { /* no room for the terminating null */
        dst[0] = 0;
        *retval = (size_t)-1;
        __c23_constraint_violation("mbsrtowcs_s: no null within dstmax", NULL,
                                   EINVAL);
        return EINVAL;
      }
      dst[n] = 0;
      *src = NULL;
      *retval = n;
      return 0;
    }
    if (n == (size_t)len) { /* len wide characters stored, no null yet */
      if ((size_t)len >= (size_t)dstmax) {
        dst[0] = 0;
        *retval = (size_t)-1;
        __c23_constraint_violation("mbsrtowcs_s: no null within dstmax", NULL,
                                   EINVAL);
        return EINVAL;
      }
      dst[len] = 0;
      *src = s;
      *retval = n;
      return 0;
    }
    if (n >= (size_t)dstmax) { /* only reachable when len > dstmax */
      dst[0] = 0;
      *retval = (size_t)-1;
      __c23_constraint_violation("mbsrtowcs_s: no null within dstmax", NULL,
                                 EINVAL);
      return EINVAL;
    }
    dst[n++] = wc;
    s += r;
  }
}

/* ---- wcsrtombs_s (K.3.9.3.2.2) ------------------------------------------- */

errno_t wcsrtombs_s(size_t *restrict retval, char *restrict dst,
                    rsize_t dstmax, const wchar_t **restrict src, rsize_t len,
                    mbstate_t *restrict ps) {
  const wchar_t *w;
  size_t n = 0;

  if (retval == NULL || src == NULL || *src == NULL || ps == NULL ||
      (dst == NULL ? dstmax != 0
                   : (dstmax == 0 || dstmax > RSIZE_MAX || len > RSIZE_MAX))) {
    if (dst != NULL && dstmax > 0 && dstmax < RSIZE_MAX)
      dst[0] = '\0';
    if (retval != NULL)
      *retval = (size_t)-1;
    __c23_constraint_violation("wcsrtombs_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  w = *src;
  if (dst == NULL) { /* count only: len is ignored (footnote 453) */
    mbstate_t st = *ps;
    for (;;) {
      unsigned char buf[4];
      int nb;
      if (*w == 0)
        break;
      nb = utf8_put((char *)buf, (unsigned)*w);
      if (nb == 0) {
        *retval = (size_t)-1; /* encoding error */
        return EILSEQ;
      }
      n += (size_t)nb;
      w++;
    }
    *retval = n;
    return 0;
  }
  for (;;) {
    unsigned char buf[4];
    int nb, i;
    size_t limit;
    if (*w == 0) { /* terminating null: n is min(len, dstmax) */
      limit = (size_t)len < (size_t)dstmax ? (size_t)len : (size_t)dstmax;
      if (n >= limit) { /* stopped at the limit without a null */
        if ((size_t)len >= (size_t)dstmax) {
          dst[0] = '\0';
          *retval = (size_t)-1;
          __c23_constraint_violation("wcsrtombs_s: no null within dstmax",
                                     NULL, EINVAL);
          return EINVAL;
        }
        dst[n] = '\0';
        *src = w;
        *retval = n;
        return 0;
      }
      dst[n] = '\0';
      *src = NULL;
      *retval = n;
      return 0;
    }
    nb = utf8_put((char *)buf, (unsigned)*w);
    if (nb == 0) {
      *retval = (size_t)-1; /* encoding error */
      return EILSEQ;
    }
    /* non-null character: n is min(len, dstmax-1) */
    limit = (size_t)len < (size_t)dstmax - 1 ? (size_t)len
                                             : (size_t)dstmax - 1;
    if (n + (size_t)nb > limit) { /* stopped at the limit */
      if ((size_t)len >= (size_t)dstmax) {
        dst[0] = '\0';
        *retval = (size_t)-1;
        __c23_constraint_violation("wcsrtombs_s: no null within dstmax", NULL,
                                   EINVAL);
        return EINVAL;
      }
      dst[n] = '\0';
      *src = w;
      *retval = n;
      return 0;
    }
    for (i = 0; i < nb; i++)
      dst[n + (size_t)i] = (char)buf[i];
    n += (size_t)nb;
    w++;
  }
}
