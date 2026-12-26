/* <inttypes.h> — format conversion of integer types. C23 §7.8.
   lean-c23 libc specification header (Wave 1; hash-locked after Gate 1).

   Target: x86_64 LP64 (docs/DESIGN.md §2). The length modifiers below assume the
   glibc LP64 <stdint.h> layout, which <stdint.h> (W1-H-FREESTANDING) provides:
     int8_t = signed char      int16_t = short          int32_t = int
     int64_t = long            int_least8_t = signed char   int_least16_t = short
     int_least32_t = int       int_least64_t = long
     int_fast8_t = signed char int_fast16_t = long      int_fast32_t = long
     int_fast64_t = long       intmax_t = long          intptr_t = long
   (all unsigned counterparts likewise; unsigned long and unsigned long long are
   both 8 bytes, so PRI*64/PRI*MAX/PRI*PTR use "l").
*/
#ifndef _INTTYPES_H
#define _INTTYPES_H

#define __STDC_VERSION_INTTYPES_H__ 202311L

/* C23 §7.8p1: <inttypes.h> includes <stdint.h>. During Wave 1 the sibling
   <stdint.h> may not exist yet in a partial checkout, so fall back to the
   greatest-width types from docs/DESIGN.md §2 (intmax_t = long). */
#if __has_include(<stdint.h>)
# include <stdint.h>
#else
typedef long int intmax_t;
typedef unsigned long int uintmax_t;
#endif

/* wchar_t for wcstoimax / wcstoumax (docs/DESIGN.md §2: wchar_t is int). */
#if __has_include(<stddef.h>)
# include <stddef.h>
#else
typedef int wchar_t;
#endif

/* §7.8p3: structure type returned by imaxdiv. */
typedef struct {
    intmax_t quot;
    intmax_t rem;
} imaxdiv_t;

/* §7.8.2: functions for greatest-width integer types. */
intmax_t imaxabs(intmax_t j);
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom);
intmax_t strtoimax(const char *restrict nptr, char **restrict endptr, int base);
uintmax_t strtoumax(const char *restrict nptr, char **restrict endptr, int base);
intmax_t wcstoimax(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base);
uintmax_t wcstoumax(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base);

/* fprintf family: signed (PRId, PRIi) */
#define PRId8          "d"
#define PRId16         "d"
#define PRId32         "d"
#define PRId64         "ld"
#define PRIdLEAST8     "d"
#define PRIdLEAST16    "d"
#define PRIdLEAST32    "d"
#define PRIdLEAST64    "ld"
#define PRIdFAST8      "d"
#define PRIdFAST16     "ld"
#define PRIdFAST32     "ld"
#define PRIdFAST64     "ld"
#define PRIdMAX        "ld"
#define PRIdPTR        "ld"

#define PRIi8          "i"
#define PRIi16         "i"
#define PRIi32         "i"
#define PRIi64         "li"
#define PRIiLEAST8     "i"
#define PRIiLEAST16    "i"
#define PRIiLEAST32    "i"
#define PRIiLEAST64    "li"
#define PRIiFAST8      "i"
#define PRIiFAST16     "li"
#define PRIiFAST32     "li"
#define PRIiFAST64     "li"
#define PRIiMAX        "li"
#define PRIiPTR        "li"

/* fprintf family: unsigned (PRIb, PRIB, PRIo, PRIu, PRIx, PRIX) */
#define PRIb8          "b"
#define PRIb16         "b"
#define PRIb32         "b"
#define PRIb64         "lb"
#define PRIbLEAST8     "b"
#define PRIbLEAST16    "b"
#define PRIbLEAST32    "b"
#define PRIbLEAST64    "lb"
#define PRIbFAST8      "b"
#define PRIbFAST16     "lb"
#define PRIbFAST32     "lb"
#define PRIbFAST64     "lb"
#define PRIbMAX        "lb"
#define PRIbPTR        "lb"

#define PRIB8          "B"
#define PRIB16         "B"
#define PRIB32         "B"
#define PRIB64         "lB"
#define PRIBLEAST8     "B"
#define PRIBLEAST16    "B"
#define PRIBLEAST32    "B"
#define PRIBLEAST64    "lB"
#define PRIBFAST8      "B"
#define PRIBFAST16     "lB"
#define PRIBFAST32     "lB"
#define PRIBFAST64     "lB"
#define PRIBMAX        "lB"
#define PRIBPTR        "lB"

#define PRIo8          "o"
#define PRIo16         "o"
#define PRIo32         "o"
#define PRIo64         "lo"
#define PRIoLEAST8     "o"
#define PRIoLEAST16    "o"
#define PRIoLEAST32    "o"
#define PRIoLEAST64    "lo"
#define PRIoFAST8      "o"
#define PRIoFAST16     "lo"
#define PRIoFAST32     "lo"
#define PRIoFAST64     "lo"
#define PRIoMAX        "lo"
#define PRIoPTR        "lo"

#define PRIu8          "u"
#define PRIu16         "u"
#define PRIu32         "u"
#define PRIu64         "lu"
#define PRIuLEAST8     "u"
#define PRIuLEAST16    "u"
#define PRIuLEAST32    "u"
#define PRIuLEAST64    "lu"
#define PRIuFAST8      "u"
#define PRIuFAST16     "lu"
#define PRIuFAST32     "lu"
#define PRIuFAST64     "lu"
#define PRIuMAX        "lu"
#define PRIuPTR        "lu"

#define PRIx8          "x"
#define PRIx16         "x"
#define PRIx32         "x"
#define PRIx64         "lx"
#define PRIxLEAST8     "x"
#define PRIxLEAST16    "x"
#define PRIxLEAST32    "x"
#define PRIxLEAST64    "lx"
#define PRIxFAST8      "x"
#define PRIxFAST16     "lx"
#define PRIxFAST32     "lx"
#define PRIxFAST64     "lx"
#define PRIxMAX        "lx"
#define PRIxPTR        "lx"

#define PRIX8          "X"
#define PRIX16         "X"
#define PRIX32         "X"
#define PRIX64         "lX"
#define PRIXLEAST8     "X"
#define PRIXLEAST16    "X"
#define PRIXLEAST32    "X"
#define PRIXLEAST64    "lX"
#define PRIXFAST8      "X"
#define PRIXFAST16     "lX"
#define PRIXFAST32     "lX"
#define PRIXFAST64     "lX"
#define PRIXMAX        "lX"
#define PRIXPTR        "lX"

/* fscanf family: signed (SCNd, SCNi) */
#define SCNd8          "hhd"
#define SCNd16         "hd"
#define SCNd32         "d"
#define SCNd64         "ld"
#define SCNdLEAST8     "hhd"
#define SCNdLEAST16    "hd"
#define SCNdLEAST32    "d"
#define SCNdLEAST64    "ld"
#define SCNdFAST8      "hhd"
#define SCNdFAST16     "ld"
#define SCNdFAST32     "ld"
#define SCNdFAST64     "ld"
#define SCNdMAX        "ld"
#define SCNdPTR        "ld"

#define SCNi8          "hhi"
#define SCNi16         "hi"
#define SCNi32         "i"
#define SCNi64         "li"
#define SCNiLEAST8     "hhi"
#define SCNiLEAST16    "hi"
#define SCNiLEAST32    "i"
#define SCNiLEAST64    "li"
#define SCNiFAST8      "hhi"
#define SCNiFAST16     "li"
#define SCNiFAST32     "li"
#define SCNiFAST64     "li"
#define SCNiMAX        "li"
#define SCNiPTR        "li"

/* fscanf family: unsigned (SCNb, SCNo, SCNu, SCNx) */
#define SCNb8          "hhb"
#define SCNb16         "hb"
#define SCNb32         "b"
#define SCNb64         "lb"
#define SCNbLEAST8     "hhb"
#define SCNbLEAST16    "hb"
#define SCNbLEAST32    "b"
#define SCNbLEAST64    "lb"
#define SCNbFAST8      "hhb"
#define SCNbFAST16     "lb"
#define SCNbFAST32     "lb"
#define SCNbFAST64     "lb"
#define SCNbMAX        "lb"
#define SCNbPTR        "lb"

#define SCNo8          "hho"
#define SCNo16         "ho"
#define SCNo32         "o"
#define SCNo64         "lo"
#define SCNoLEAST8     "hho"
#define SCNoLEAST16    "ho"
#define SCNoLEAST32    "o"
#define SCNoLEAST64    "lo"
#define SCNoFAST8      "hho"
#define SCNoFAST16     "lo"
#define SCNoFAST32     "lo"
#define SCNoFAST64     "lo"
#define SCNoMAX        "lo"
#define SCNoPTR        "lo"

#define SCNu8          "hhu"
#define SCNu16         "hu"
#define SCNu32         "u"
#define SCNu64         "lu"
#define SCNuLEAST8     "hhu"
#define SCNuLEAST16    "hu"
#define SCNuLEAST32    "u"
#define SCNuLEAST64    "lu"
#define SCNuFAST8      "hhu"
#define SCNuFAST16     "lu"
#define SCNuFAST32     "lu"
#define SCNuFAST64     "lu"
#define SCNuMAX        "lu"
#define SCNuPTR        "lu"

#define SCNx8          "hhx"
#define SCNx16         "hx"
#define SCNx32         "x"
#define SCNx64         "lx"
#define SCNxLEAST8     "hhx"
#define SCNxLEAST16    "hx"
#define SCNxLEAST32    "x"
#define SCNxLEAST64    "lx"
#define SCNxFAST8      "hhx"
#define SCNxFAST16     "lx"
#define SCNxFAST32     "lx"
#define SCNxFAST64     "lx"
#define SCNxMAX        "lx"
#define SCNxPTR        "lx"


#endif /* _INTTYPES_H */
