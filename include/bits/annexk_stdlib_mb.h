/* bits/annexk_stdlib_mb.h -- C23 Annex K bounds-checking interfaces of wctomb_s, mbstowcs_s and wcstombs_s of <stdlib.h>, declared when
   __STDC_WANT_LIB_EXT1__ == 1.  Owner: task PH3-ANNEXK-IO (K2). */
#ifndef __C23_ANNEXK_STDLIB_MB_H
#define __C23_ANNEXK_STDLIB_MB_H
#include <stdlib.h>                 /* wchar_t, size_t, NULL */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.7.1.1 wctomb_s: stores the number of bytes written through *status */
errno_t wctomb_s(int *restrict status, char *restrict s, rsize_t smax,
                 wchar_t wc);

/* K.3.7.2.1 mbstowcs_s / K.3.7.2.2 wcstombs_s: *retval receives the number
 * of converted elements (excluding the terminating null); when dst is NULL
 * only the count is produced. */
errno_t mbstowcs_s(size_t *restrict retval, wchar_t *restrict dst,
                   rsize_t dstmax, const char *restrict src, rsize_t len);
errno_t wcstombs_s(size_t *restrict retval, char *restrict dst,
                   rsize_t dstmax, const wchar_t *restrict src, rsize_t len);

#endif
