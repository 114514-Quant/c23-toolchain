/* bits/annexk_wchar_io.h -- C23 Annex K bounds-checking interfaces of the formatted I/O and conversion functions of <wchar.h>, declared when
   __STDC_WANT_LIB_EXT1__ == 1.  Owner: task PH3-ANNEXK-IO (K2). */
#ifndef __C23_ANNEXK_WCHAR_IO_H
#define __C23_ANNEXK_WCHAR_IO_H
#include <wchar.h>                  /* wchar_t, mbstate_t, FILE, va_list, size_t */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.9.1 formatted wide-character output */
int fwprintf_s(FILE *restrict stream, const wchar_t *restrict format, ...);
int snwprintf_s(wchar_t *restrict s, size_t n,
                const wchar_t *restrict format, ...);
int swprintf_s(wchar_t *restrict s, size_t n, const wchar_t *restrict format,
               ...);
int vfwprintf_s(FILE *restrict stream, const wchar_t *restrict format,
                va_list arg);
int vsnwprintf_s(wchar_t *restrict s, size_t n,
                 const wchar_t *restrict format, va_list arg);
int vswprintf_s(wchar_t *restrict s, size_t n, const wchar_t *restrict format,
                va_list arg);
int vwprintf_s(const wchar_t *restrict format, va_list arg);
int wprintf_s(const wchar_t *restrict format, ...);

/* K.3.9.3 formatted wide-character input */
int fwscanf_s(FILE *restrict stream, const wchar_t *restrict format, ...);
int swscanf_s(const wchar_t *restrict s, const wchar_t *restrict format, ...);
int vfwscanf_s(FILE *restrict stream, const wchar_t *restrict format,
               va_list arg);
int vswscanf_s(const wchar_t *restrict s, const wchar_t *restrict format,
               va_list arg);
int vwscanf_s(const wchar_t *restrict format, va_list arg);
int wscanf_s(const wchar_t *restrict format, ...);

/* K.3.9.2 wide-character string conversion (C23 7.29.6 _s forms) */
errno_t mbsrtowcs_s(size_t *restrict retval, wchar_t *restrict dst,
                    rsize_t dstmax, const char **restrict src, rsize_t len,
                    mbstate_t *restrict ps);
errno_t wcrtomb_s(size_t *restrict retval, char *restrict dst, rsize_t dstsz,
                  wchar_t c, mbstate_t *restrict ps);
errno_t wcsrtombs_s(size_t *restrict retval, char *restrict dst,
                    rsize_t dstmax, const wchar_t **restrict src, rsize_t len,
                    mbstate_t *restrict ps);

#endif
