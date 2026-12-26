/* <wchar.h> — C23 wide-character utilities (ISO/IEC 9899:2024 §7.31).
 *
 * Self-contained: defines the base types it needs (size_t, wchar_t, wint_t,
 * mbstate_t, NULL, WEOF, FILE, va_list) with definitions identical to the ones
 * <stddef.h>, <stdint.h>, <stdarg.h> and <stdio.h> use, so the headers can be
 * included together in any order (C11+ allows identical typedef redefinition).
 *
 * Target decisions (docs/DESIGN.md §2): wchar_t is int (UTF-32 code units),
 * wint_t is unsigned int, the only locale is "C" with UTF-8 multibyte encoding.
 * Uses only the builtins listed in docs/DESIGN.md §3, so the header compiles
 * both with c23cc and with clang 15 (-std=c2x).
 */

#ifndef __C23_WCHAR_H
#define __C23_WCHAR_H

/* ---- base types and macros (same spellings as <stddef.h>/<stdint.h>) ---- */

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef unsigned long size_t;
typedef int wchar_t;
typedef unsigned int wint_t;

/* mbstate_t is shared with <uchar.h>; the guard keeps the struct defined once.
 * Zero-initialization (or an all-zero object) is the initial conversion state.
 * The layout is private to the implementation; 8 bytes hold the pending UTF-8
 * bytes of an incomplete sequence. */
#ifndef __C23_MBSTATE_T_DEFINED
#define __C23_MBSTATE_T_DEFINED
typedef struct {
  unsigned int __c23_count;
  unsigned int __c23_value;
} mbstate_t;
#endif

/* FILE and va_list come from <stdio.h>/<stdarg.h>; declare the same types. */
typedef struct _c23_FILE FILE;
typedef __builtin_va_list va_list;

/* WEOF: a wint_t value that cannot name any valid wide character. */
#define WEOF ((wint_t)0xffffffffu)

/* ---- macros from <limits.h>/<stdint.h> that C23 requires here ---- */
/* (WCHAR_MIN/WCHAR_MAX live in <stdint.h>; wchar_t is int on this target.) */
#ifndef WCHAR_MIN
#define WCHAR_MIN (-2147483647 - 1)
#endif
#ifndef WCHAR_MAX
#define WCHAR_MAX 2147483647
#endif

/* ---- single-byte / wide-character conversion ---- */

wint_t btowc(int c);
int wctob(wint_t c);

/* ---- multibyte restartable state ---- */

int mbsinit(const mbstate_t *ps);
size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict ps);
size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n,
               mbstate_t *restrict ps);
size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict ps);
size_t mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len,
                 mbstate_t *restrict ps);
size_t wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len,
                 mbstate_t *restrict ps);

/* ---- wide-character string functions ---- */

size_t wcslen(const wchar_t *s);

wchar_t *wcscpy(wchar_t *restrict s1, const wchar_t *restrict s2);
wchar_t *wcsncpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
wchar_t *wmemcpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2, size_t n);
wchar_t *wcscat(wchar_t *restrict s1, const wchar_t *restrict s2);
wchar_t *wcsncat(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);

int wcscmp(const wchar_t *s1, const wchar_t *s2);
int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n);
int wmemcmp(const wchar_t *s1, const wchar_t *s2, size_t n);
int wcscoll(const wchar_t *s1, const wchar_t *s2);
size_t wcsxfrm(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);

wchar_t *wcschr(const wchar_t *s, wchar_t c);
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
size_t wcsspn(const wchar_t *s1, const wchar_t *s2);
size_t wcscspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcstok(wchar_t *restrict s1, const wchar_t *restrict s2,
                wchar_t **restrict ptr);
wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n);

/* ---- numeric conversion ---- */

double wcstod(const wchar_t *restrict nptr, wchar_t **restrict endptr);
float wcstof(const wchar_t *restrict nptr, wchar_t **restrict endptr);
long double wcstold(const wchar_t *restrict nptr, wchar_t **restrict endptr);
#ifdef __DEC32_MANT_DIG__
/* 7.31.4.1.2: decimal floating conversions (U3/D3, FIX-P2-MAN102). */
_Decimal32 wcstod32(const wchar_t *restrict nptr, wchar_t **restrict endptr);
_Decimal64 wcstod64(const wchar_t *restrict nptr, wchar_t **restrict endptr);
_Decimal128 wcstod128(const wchar_t *restrict nptr, wchar_t **restrict endptr);
#endif
long wcstol(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base);
unsigned long wcstoul(const wchar_t *restrict nptr, wchar_t **restrict endptr,
                      int base);
long long wcstoll(const wchar_t *restrict nptr, wchar_t **restrict endptr,
                  int base);
unsigned long long wcstoull(const wchar_t *restrict nptr,
                            wchar_t **restrict endptr, int base);

/* ---- formatted wide-character output/input ---- */

int fwprintf(FILE *restrict stream, const wchar_t *restrict format, ...);
int fwscanf(FILE *restrict stream, const wchar_t *restrict format, ...);
int swprintf(wchar_t *restrict ws, size_t n, const wchar_t *restrict format,
             ...);
int swscanf(const wchar_t *restrict ws, const wchar_t *restrict format, ...);
int vfwprintf(FILE *restrict stream, const wchar_t *restrict format,
              va_list arg);
int vfwscanf(FILE *restrict stream, const wchar_t *restrict format,
             va_list arg);
int vswprintf(wchar_t *restrict ws, size_t n, const wchar_t *restrict format,
              va_list arg);
int vswscanf(const wchar_t *restrict ws, const wchar_t *restrict format,
             va_list arg);
int vwprintf(const wchar_t *restrict format, va_list arg);
int vwscanf(const wchar_t *restrict format, va_list arg);
int wprintf(const wchar_t *restrict format, ...);
int wscanf(const wchar_t *restrict format, ...);

/* ---- wide-character file I/O ---- */

wint_t fgetwc(FILE *stream);
wchar_t *fgetws(wchar_t *restrict s, int n, FILE *restrict stream);
wint_t fputwc(wchar_t c, FILE *stream);
int fputws(const wchar_t *restrict s, FILE *restrict stream);
int fwide(FILE *stream, int mode);
wint_t getwc(FILE *stream);
wint_t getwchar(void);
wint_t putwc(wchar_t c, FILE *stream);
wint_t putwchar(wchar_t c);
wint_t ungetwc(wint_t c, FILE *stream);

/* ---- time (struct tm is completed by <time.h>) ---- */

struct tm;
size_t wcsftime(wchar_t *restrict s, size_t maxsize,
                const wchar_t *restrict format, const struct tm *restrict tm);

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>
#include <bits/annexk_wchar_str.h>
#include <bits/annexk_wchar_io.h>
#endif

#endif /* __C23_WCHAR_H */
