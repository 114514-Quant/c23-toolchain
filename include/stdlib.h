/*
 * <stdlib.h> — C23 standard library header (specification, Wave 1).
 *
 * Declares the complete C23 (ISO/IEC 9899:2024) <stdlib.h> interface:
 * memory management, process control, sorting/searching, integer arithmetic,
 * pseudo-random sequences and (basic) multibyte character handling.
 *
 * Per C23 7.19p1 this header also defines size_t, wchar_t and NULL, so the
 * header is self-contained: it compiles standalone with -nostdinc and can be
 * included before or after <stddef.h> (the typedefs are identical, which
 * C11+ permits).  Target: x86_64 SysV, LP64 (size_t = unsigned long,
 * wchar_t = int, UTF-32).  Only C23 + the builtins listed in
 * docs/DESIGN.md §3 are used; compiles with clang 15 and c23cc.
 */
#ifndef _C23_STDLIB_H
#define _C23_STDLIB_H

/* ------------------------------------------------------------------ */
/* Types (C23 7.22p1: also defined here)                               */
/* ------------------------------------------------------------------ */

typedef unsigned long size_t;
typedef int wchar_t;

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    long quot;
    long rem;
} ldiv_t;

typedef struct {
    long long quot;
    long long rem;
} lldiv_t;

/* ------------------------------------------------------------------ */
/* Macros                                                              */
/* ------------------------------------------------------------------ */

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

/* The pseudo-random sequence follows the C standard's example generator
 * (see 7.22.2.1 footnote): RAND_MAX is 2^31 - 1. */
#define RAND_MAX 0x7fffffff

/* Locale "C" only; the multibyte encoding is UTF-8. */
#define MB_CUR_MAX ((size_t)4)

/* ------------------------------------------------------------------ */
/* 7.22.1  Conversion of numeric strings                               */
/* ------------------------------------------------------------------ */

double atof(const char *nptr);
int atoi(const char *nptr);
long atol(const char *nptr);
long long atoll(const char *nptr);

double strtod(const char *restrict nptr, char **restrict endptr);
float strtof(const char *restrict nptr, char **restrict endptr);
long double strtold(const char *restrict nptr, char **restrict endptr);

long strtol(const char *restrict nptr, char **restrict endptr, int base);
long long strtoll(const char *restrict nptr, char **restrict endptr, int base);
unsigned long strtoul(const char *restrict nptr, char **restrict endptr, int base);
unsigned long long strtoull(const char *restrict nptr, char **restrict endptr, int base);

int strfromd(char *restrict s, size_t n, const char *restrict format, double fp);
int strfromf(char *restrict s, size_t n, const char *restrict format, float fp);
int strfroml(char *restrict s, size_t n, const char *restrict format, long double fp);

#ifdef __DEC32_MANT_DIG__
/* 7.24.1.6 / 7.24.1.5: decimal floating conversions (U3/D3, FIX-P2-MAN102). */
_Decimal32 strtod32(const char *restrict nptr, char **restrict endptr);
_Decimal64 strtod64(const char *restrict nptr, char **restrict endptr);
_Decimal128 strtod128(const char *restrict nptr, char **restrict endptr);
int strfromd32(char *restrict s, size_t n, const char *restrict format, _Decimal32 fp);
int strfromd64(char *restrict s, size_t n, const char *restrict format, _Decimal64 fp);
int strfromd128(char *restrict s, size_t n, const char *restrict format, _Decimal128 fp);
#endif

/* ------------------------------------------------------------------ */
/* 7.22.2  Pseudo-random sequence generation                           */
/* ------------------------------------------------------------------ */

int rand(void);
void srand(unsigned int seed);

/* ------------------------------------------------------------------ */
/* 7.22.3  Memory management                                           */
/* ------------------------------------------------------------------ */

void *aligned_alloc(size_t alignment, size_t size);
void *calloc(size_t nmemb, size_t size);
void free(void *ptr);
void free_sized(void *ptr, size_t size);
void free_aligned_sized(void *ptr, size_t alignment, size_t size);
void *malloc(size_t size);
void *realloc(void *ptr, size_t size);
size_t memalignment(const void *ptr);

/* ------------------------------------------------------------------ */
/* 7.22.4  Communication with the environment                          */
/* ------------------------------------------------------------------ */

_Noreturn void abort(void);
int atexit(void (*func)(void));
int at_quick_exit(void (*func)(void));
_Noreturn void exit(int status);
_Noreturn void _Exit(int status);
_Noreturn void quick_exit(int status);
int system(const char *string);
char *getenv(const char *name);

/* ------------------------------------------------------------------ */
/* 7.22.5  Searching and sorting                                       */
/* ------------------------------------------------------------------ */

void *bsearch(const void *key, const void *base,
              size_t nmemb, size_t size,
              int (*compar)(const void *, const void *));
void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *));

/* ------------------------------------------------------------------ */
/* 7.22.6  Integer arithmetic                                          */
/* ------------------------------------------------------------------ */

int abs(int j);
long labs(long j);
long long llabs(long long j);

div_t div(int numer, int denom);
ldiv_t ldiv(long numer, long denom);
lldiv_t lldiv(long long numer, long long denom);

/* ------------------------------------------------------------------ */
/* 7.22.7  Multibyte/wide character conversion (UTF-8, locale "C")     */
/* ------------------------------------------------------------------ */

int mblen(const char *s, size_t n);
int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n);
int wctomb(char *s, wchar_t wchar);
size_t mbstowcs(wchar_t *restrict pwcs, const char *restrict s, size_t n);
size_t wcstombs(char *restrict s, const wchar_t *restrict pwcs, size_t n);

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_stdlib.h>
#endif

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>
#include <bits/annexk_handler.h>
#include <bits/annexk_stdlib.h>
#include <bits/annexk_stdlib_mb.h>
#endif

#endif /* _C23_STDLIB_H */
