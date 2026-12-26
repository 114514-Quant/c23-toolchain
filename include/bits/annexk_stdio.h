/* bits/annexk_stdio.h -- C23 Annex K bounds-checking interfaces of <stdio.h>, declared when
   __STDC_WANT_LIB_EXT1__ == 1.  Owner: task PH3-ANNEXK-IO (K2). */
#ifndef __C23_ANNEXK_STDIO_H
#define __C23_ANNEXK_STDIO_H
#include <stdio.h>                  /* FILE, va_list, size_t, NULL */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.5.2.2: L_tmpnam_s is the size needed for a tmpnam_s buffer.
 * K.3.5.2.3: TMP_MAX_S is the number of unique names tmpnam_s may generate. */
#define L_tmpnam_s 64
#define TMP_MAX_S 10000

/* K.3.5.1 file-access functions */
errno_t tmpfile_s(FILE *restrict *restrict s);
errno_t tmpnam_s(char *restrict s, rsize_t maxsize);
errno_t fopen_s(FILE *restrict *restrict streamptr,
                const char *restrict filename, const char *restrict mode);
errno_t freopen_s(FILE *restrict *restrict newstreamptr,
                  const char *restrict filename, const char *restrict mode,
                  FILE *restrict stream);

/* K.3.5.3 formatted output (fprintf_s family) */
int fprintf_s(FILE *restrict stream, const char *restrict format, ...);
int printf_s(const char *restrict format, ...);
int snprintf_s(char *restrict s, rsize_t n, const char *restrict format, ...);
int sprintf_s(char *restrict s, rsize_t n, const char *restrict format, ...);
int vfprintf_s(FILE *restrict stream, const char *restrict format,
               va_list arg);
int vprintf_s(const char *restrict format, va_list arg);
int vsnprintf_s(char *restrict s, rsize_t n, const char *restrict format,
                va_list arg);
int vsprintf_s(char *restrict s, rsize_t n, const char *restrict format,
               va_list arg);

/* K.3.5.3.2 formatted input (fscanf_s family): the c, s and [ conversions
 * take a pair of arguments (pointer, rsize_t size) unless suppressed */
int fscanf_s(FILE *restrict stream, const char *restrict format, ...);
int scanf_s(const char *restrict format, ...);
int sscanf_s(const char *restrict s, const char *restrict format, ...);
int vfscanf_s(FILE *restrict stream, const char *restrict format,
              va_list arg);
int vscanf_s(const char *restrict format, va_list arg);
int vsscanf_s(const char *restrict s, const char *restrict format, va_list arg);

/* K.3.5.4.1 gets_s */
char *gets_s(char *s, rsize_t n);

#endif
