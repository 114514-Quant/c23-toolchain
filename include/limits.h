/* <limits.h> — C23 §7.10 / §5.2.5.3.2 characteristics of integer types.
   Target: x86_64 Linux, LP64, char is signed (docs/DESIGN.md §2). */
#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT 8

/* Widths (C23 §5.2.5.3.2). */
#define BOOL_WIDTH 1
#define CHAR_WIDTH 8
#define SCHAR_WIDTH 8
#define UCHAR_WIDTH 8
#define SHRT_WIDTH 16
#define USHRT_WIDTH 16
#define INT_WIDTH 32
#define UINT_WIDTH 32
#define LONG_WIDTH 64
#define ULONG_WIDTH 64
#define LLONG_WIDTH 64
#define ULLONG_WIDTH 64

/* Maximum width of a bit-precise integer type (_BitInt(N)). */
#define BITINT_MAXWIDTH 65535

/* Maximum number of bytes in any multibyte character (UTF-8, locale "C"). */
#define MB_LEN_MAX 4

#define SCHAR_MIN (-128)
#define SCHAR_MAX 127
#define UCHAR_MAX 255

/* char is signed on this target. */
#define CHAR_MIN SCHAR_MIN
#define CHAR_MAX SCHAR_MAX

#define SHRT_MIN (-32767 - 1)
#define SHRT_MAX 32767
#define USHRT_MAX 65535

#define INT_MIN (-2147483647 - 1)
#define INT_MAX 2147483647
#define UINT_MAX 4294967295U

#define LONG_MIN (-9223372036854775807L - 1)
#define LONG_MAX 9223372036854775807L
#define ULONG_MAX 18446744073709551615UL

#define LLONG_MIN (-9223372036854775807LL - 1)
#define LLONG_MAX 9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_limits.h>
#endif

#endif /* _LIMITS_H */
