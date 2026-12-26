/* bits/annexk_wchar_str.h -- C23 Annex K bounds-checking interfaces of the string and memory
   functions of <wchar.h>, declared when __STDC_WANT_LIB_EXT1__ == 1.  Owner: task
   PH3-ANNEXK-STR (K1).  Functions: K.3.9.2.  Implementation: libc/src/annexk/wstr_s/. */
#ifndef __C23_ANNEXK_WCHAR_STR_H
#define __C23_ANNEXK_WCHAR_STR_H
#include <stddef.h>
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>



/* K.3.9.2.1 wcscpy_s: copy the wide string s2 (at most s1max-1 wide characters plus
   the null terminator) into s1.  On a violation with valid s1/s1max, s1[0] is set to
   the null wide character. */
errno_t wcscpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2);

/* K.3.9.2.2 wcsncpy_s: copy at most n wide characters from s2 into s1, always
   null-terminating.  Truncation to n characters is allowed only when n < s1max; when
   s2 fits entirely, s1max must exceed its length.  Unlike wcsncpy, no zero padding. */
errno_t wcsncpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n);

/* K.3.9.2.3 wmemcpy_s: copy n wide characters from s2 to s1.  On a violation with
   valid s1/s1max, s1[0] is zeroed. */
errno_t wmemcpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n);

/* K.3.9.2.4 wmemmove_s: like wmemcpy_s, but overlapping objects are allowed. */
errno_t wmemmove_s(wchar_t *s1, rsize_t s1max, const wchar_t *s2, rsize_t n);

/* K.3.9.2.5 wcscat_s: append s2 to s1 (at most s1max-1 wide characters in total). */
errno_t wcscat_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2);

/* K.3.9.2.6 wcsncat_s: append at most n wide characters of s2 to s1, always
   null-terminating; truncation is a runtime-constraint violation. */
errno_t wcsncat_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n);

/* K.3.9.2.7 wcstok_s: reentrant wcstok with an explicit context (*ptr) and the
   remaining capacity *s1max (an in/out parameter: on return it holds the number of
   elements remaining in the buffer, including the final null terminator). */
wchar_t *wcstok_s(const wchar_t *restrict s1, rsize_t *restrict s1max,
                  const wchar_t *restrict s2, wchar_t **restrict ptr);

/* K.3.9.2.8 wcsnlen_s: the length of s, or smax if no null terminator occurs within
   the first smax elements.  No runtime constraints: s may be null (returns 0). */
size_t wcsnlen_s(const wchar_t *s, size_t smax);

#endif
