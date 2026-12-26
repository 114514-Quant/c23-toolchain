/* <uchar.h> — C23 Unicode utilities (ISO/IEC 9899:2024 §7.30).
 *
 * Self-contained: defines the base types it needs (size_t, mbstate_t) with
 * definitions identical to <stddef.h>/<wchar.h>, so the headers can be
 * included together in any order.
 *
 * C23 §7.30p2: char8_t, char16_t and char32_t are typedefs declared by this
 * header (they are keywords only in C++).
 * Target decisions (docs/DESIGN.md §2): char8_t = unsigned char,
 * char16_t = unsigned short, char32_t = unsigned int; the multibyte encoding
 * is UTF-8 in the only supported locale "C".
 */

#ifndef __C23_UCHAR_H
#define __C23_UCHAR_H

#ifndef __cplusplus

typedef unsigned char char8_t;
typedef unsigned short char16_t;
typedef unsigned int char32_t;

#endif /* __cplusplus */

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef unsigned long size_t;

/* mbstate_t is shared with <wchar.h>; the guard keeps the struct defined once.
 * Zero-initialization (or an all-zero object) is the initial conversion state. */
#ifndef __C23_MBSTATE_T_DEFINED
#define __C23_MBSTATE_T_DEFINED
typedef struct {
  unsigned int __c23_count;
  unsigned int __c23_value;
} mbstate_t;
#endif

/* The multibyte encodings used by these functions (C23 §7.30.1). */
#ifndef __STDC_UTF_8__
#define __STDC_UTF_8__ 1
#endif
#ifndef __STDC_UTF_16__
#define __STDC_UTF_16__ 1
#endif

/* Restartable conversions between UTF-8 multibyte characters and the fixed
 * width character types. Return values follow C23 §7.30.1:
 *   0                the converted character is the null character
 *   n in [1, nmax]   number of bytes of s consumed
 *   (size_t)-2       the next nmax bytes form an incomplete character
 *   (size_t)-1       encoding error (EILSEQ)
 *   (size_t)-3       (mbrtoc16 only) the next char16_t comes from a pending
 *                    surrogate pair, no input byte consumed */
size_t mbrtoc8(char8_t *restrict pc8, const char *restrict s, size_t nmax,
               mbstate_t *restrict ps);
size_t c8rtomb(char *restrict s, char8_t c8, mbstate_t *restrict ps);
size_t mbrtoc16(char16_t *restrict pc16, const char *restrict s, size_t nmax,
                mbstate_t *restrict ps);
size_t c16rtomb(char *restrict s, char16_t c16, mbstate_t *restrict ps);
size_t mbrtoc32(char32_t *restrict pc32, const char *restrict s, size_t nmax,
                mbstate_t *restrict ps);
size_t c32rtomb(char *restrict s, char32_t c32, mbstate_t *restrict ps);

#endif /* __C23_UCHAR_H */
