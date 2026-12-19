/* <stdbit.h> — bit and byte utilities. C23 §7.18.
   lean-c23 libc specification header (Wave 1; hash-locked after Gate 1).

   Signatures follow ISO/IEC 9899:2024 (N3220) exactly:
   - leading/trailing/first/count/bit_width families return unsigned int;
   - has_single_bit returns bool (_Bool);
   - bit_floor / bit_ceil return the type of their parameter.
   The type-generic macros dispatch on sizeof, which keeps the argument to a
   single evaluation (sizeof does not evaluate it) and works for every
   unsigned integer type of a given width, as C23 §7.18 requires.
*/
#ifndef _STDBIT_H
#define _STDBIT_H

#define __STDC_VERSION_STDBIT_H__ 202311L

/* §7.18.2: endianness. The values are unequal integer constant expressions;
   the execution environment (x86_64) is little-endian. */
#define __STDC_ENDIAN_LITTLE__ 1
#define __STDC_ENDIAN_BIG__ 2
#define __STDC_ENDIAN_NATIVE__ 1

/* §7.18.3 Count leading zeros */
unsigned int stdc_leading_zeros_uc(unsigned char value);
unsigned int stdc_leading_zeros_us(unsigned short value);
unsigned int stdc_leading_zeros_ui(unsigned int value);
unsigned int stdc_leading_zeros_ul(unsigned long int value);
unsigned int stdc_leading_zeros_ull(unsigned long long int value);

/* §7.18.4 Count leading ones */
unsigned int stdc_leading_ones_uc(unsigned char value);
unsigned int stdc_leading_ones_us(unsigned short value);
unsigned int stdc_leading_ones_ui(unsigned int value);
unsigned int stdc_leading_ones_ul(unsigned long int value);
unsigned int stdc_leading_ones_ull(unsigned long long int value);

/* §7.18.5 Count trailing zeros */
unsigned int stdc_trailing_zeros_uc(unsigned char value);
unsigned int stdc_trailing_zeros_us(unsigned short value);
unsigned int stdc_trailing_zeros_ui(unsigned int value);
unsigned int stdc_trailing_zeros_ul(unsigned long int value);
unsigned int stdc_trailing_zeros_ull(unsigned long long int value);

/* §7.18.6 Count trailing ones */
unsigned int stdc_trailing_ones_uc(unsigned char value);
unsigned int stdc_trailing_ones_us(unsigned short value);
unsigned int stdc_trailing_ones_ui(unsigned int value);
unsigned int stdc_trailing_ones_ul(unsigned long int value);
unsigned int stdc_trailing_ones_ull(unsigned long long int value);

/* §7.18.7 First leading zero */
unsigned int stdc_first_leading_zero_uc(unsigned char value);
unsigned int stdc_first_leading_zero_us(unsigned short value);
unsigned int stdc_first_leading_zero_ui(unsigned int value);
unsigned int stdc_first_leading_zero_ul(unsigned long int value);
unsigned int stdc_first_leading_zero_ull(unsigned long long int value);

/* §7.18.8 First leading one */
unsigned int stdc_first_leading_one_uc(unsigned char value);
unsigned int stdc_first_leading_one_us(unsigned short value);
unsigned int stdc_first_leading_one_ui(unsigned int value);
unsigned int stdc_first_leading_one_ul(unsigned long int value);
unsigned int stdc_first_leading_one_ull(unsigned long long int value);

/* §7.18.9 First trailing zero */
unsigned int stdc_first_trailing_zero_uc(unsigned char value);
unsigned int stdc_first_trailing_zero_us(unsigned short value);
unsigned int stdc_first_trailing_zero_ui(unsigned int value);
unsigned int stdc_first_trailing_zero_ul(unsigned long int value);
unsigned int stdc_first_trailing_zero_ull(unsigned long long int value);

/* §7.18.10 First trailing one */
unsigned int stdc_first_trailing_one_uc(unsigned char value);
unsigned int stdc_first_trailing_one_us(unsigned short value);
unsigned int stdc_first_trailing_one_ui(unsigned int value);
unsigned int stdc_first_trailing_one_ul(unsigned long int value);
unsigned int stdc_first_trailing_one_ull(unsigned long long int value);

/* §7.18.11 Count zeros */
unsigned int stdc_count_zeros_uc(unsigned char value);
unsigned int stdc_count_zeros_us(unsigned short value);
unsigned int stdc_count_zeros_ui(unsigned int value);
unsigned int stdc_count_zeros_ul(unsigned long int value);
unsigned int stdc_count_zeros_ull(unsigned long long int value);

/* §7.18.12 Count ones */
unsigned int stdc_count_ones_uc(unsigned char value);
unsigned int stdc_count_ones_us(unsigned short value);
unsigned int stdc_count_ones_ui(unsigned int value);
unsigned int stdc_count_ones_ul(unsigned long int value);
unsigned int stdc_count_ones_ull(unsigned long long int value);

/* §7.18.13 Single-bit check (bool per the standard; _Bool is the keyword
   spelling that also compiles with the bundled clang 15). */
_Bool stdc_has_single_bit_uc(unsigned char value);
_Bool stdc_has_single_bit_us(unsigned short value);
_Bool stdc_has_single_bit_ui(unsigned int value);
_Bool stdc_has_single_bit_ul(unsigned long int value);
_Bool stdc_has_single_bit_ull(unsigned long long int value);

/* §7.18.14 Bit width */
unsigned int stdc_bit_width_uc(unsigned char value);
unsigned int stdc_bit_width_us(unsigned short value);
unsigned int stdc_bit_width_ui(unsigned int value);
unsigned int stdc_bit_width_ul(unsigned long int value);
unsigned int stdc_bit_width_ull(unsigned long long int value);

/* §7.18.15 Bit floor */
unsigned char stdc_bit_floor_uc(unsigned char value);
unsigned short stdc_bit_floor_us(unsigned short value);
unsigned int stdc_bit_floor_ui(unsigned int value);
unsigned long int stdc_bit_floor_ul(unsigned long int value);
unsigned long long int stdc_bit_floor_ull(unsigned long long int value);

/* §7.18.16 Bit ceiling (returns 0 when the next power of 2 is not
   representable in the return type) */
unsigned char stdc_bit_ceil_uc(unsigned char value);
unsigned short stdc_bit_ceil_us(unsigned short value);
unsigned int stdc_bit_ceil_ui(unsigned int value);
unsigned long int stdc_bit_ceil_ul(unsigned long int value);
unsigned long long int stdc_bit_ceil_ull(unsigned long long int value);

/*
 * Type-generic macros (§7.18.1p5: each generic may be a macro or an external
 * identifier). Dispatch on the width of the argument; sizeof does not evaluate
 * its operand, so the argument is evaluated exactly once, by the single
 * function call in the chosen branch.
 */
#define stdc_leading_zeros(value) \
    (sizeof(value) == 1 ? stdc_leading_zeros_uc(value) : \
     sizeof(value) == 2 ? stdc_leading_zeros_us(value) : \
     sizeof(value) == 4 ? stdc_leading_zeros_ui(value) : \
     sizeof(value) == 8 ? stdc_leading_zeros_ul(value) : \
     stdc_leading_zeros_ull(value))

#define stdc_leading_ones(value) \
    (sizeof(value) == 1 ? stdc_leading_ones_uc(value) : \
     sizeof(value) == 2 ? stdc_leading_ones_us(value) : \
     sizeof(value) == 4 ? stdc_leading_ones_ui(value) : \
     sizeof(value) == 8 ? stdc_leading_ones_ul(value) : \
     stdc_leading_ones_ull(value))

#define stdc_trailing_zeros(value) \
    (sizeof(value) == 1 ? stdc_trailing_zeros_uc(value) : \
     sizeof(value) == 2 ? stdc_trailing_zeros_us(value) : \
     sizeof(value) == 4 ? stdc_trailing_zeros_ui(value) : \
     sizeof(value) == 8 ? stdc_trailing_zeros_ul(value) : \
     stdc_trailing_zeros_ull(value))

#define stdc_trailing_ones(value) \
    (sizeof(value) == 1 ? stdc_trailing_ones_uc(value) : \
     sizeof(value) == 2 ? stdc_trailing_ones_us(value) : \
     sizeof(value) == 4 ? stdc_trailing_ones_ui(value) : \
     sizeof(value) == 8 ? stdc_trailing_ones_ul(value) : \
     stdc_trailing_ones_ull(value))

#define stdc_first_leading_zero(value) \
    (sizeof(value) == 1 ? stdc_first_leading_zero_uc(value) : \
     sizeof(value) == 2 ? stdc_first_leading_zero_us(value) : \
     sizeof(value) == 4 ? stdc_first_leading_zero_ui(value) : \
     sizeof(value) == 8 ? stdc_first_leading_zero_ul(value) : \
     stdc_first_leading_zero_ull(value))

#define stdc_first_leading_one(value) \
    (sizeof(value) == 1 ? stdc_first_leading_one_uc(value) : \
     sizeof(value) == 2 ? stdc_first_leading_one_us(value) : \
     sizeof(value) == 4 ? stdc_first_leading_one_ui(value) : \
     sizeof(value) == 8 ? stdc_first_leading_one_ul(value) : \
     stdc_first_leading_one_ull(value))

#define stdc_first_trailing_zero(value) \
    (sizeof(value) == 1 ? stdc_first_trailing_zero_uc(value) : \
     sizeof(value) == 2 ? stdc_first_trailing_zero_us(value) : \
     sizeof(value) == 4 ? stdc_first_trailing_zero_ui(value) : \
     sizeof(value) == 8 ? stdc_first_trailing_zero_ul(value) : \
     stdc_first_trailing_zero_ull(value))

#define stdc_first_trailing_one(value) \
    (sizeof(value) == 1 ? stdc_first_trailing_one_uc(value) : \
     sizeof(value) == 2 ? stdc_first_trailing_one_us(value) : \
     sizeof(value) == 4 ? stdc_first_trailing_one_ui(value) : \
     sizeof(value) == 8 ? stdc_first_trailing_one_ul(value) : \
     stdc_first_trailing_one_ull(value))

#define stdc_count_zeros(value) \
    (sizeof(value) == 1 ? stdc_count_zeros_uc(value) : \
     sizeof(value) == 2 ? stdc_count_zeros_us(value) : \
     sizeof(value) == 4 ? stdc_count_zeros_ui(value) : \
     sizeof(value) == 8 ? stdc_count_zeros_ul(value) : \
     stdc_count_zeros_ull(value))

#define stdc_count_ones(value) \
    (sizeof(value) == 1 ? stdc_count_ones_uc(value) : \
     sizeof(value) == 2 ? stdc_count_ones_us(value) : \
     sizeof(value) == 4 ? stdc_count_ones_ui(value) : \
     sizeof(value) == 8 ? stdc_count_ones_ul(value) : \
     stdc_count_ones_ull(value))

#define stdc_has_single_bit(value) \
    (sizeof(value) == 1 ? stdc_has_single_bit_uc(value) : \
     sizeof(value) == 2 ? stdc_has_single_bit_us(value) : \
     sizeof(value) == 4 ? stdc_has_single_bit_ui(value) : \
     sizeof(value) == 8 ? stdc_has_single_bit_ul(value) : \
     stdc_has_single_bit_ull(value))

#define stdc_bit_width(value) \
    (sizeof(value) == 1 ? stdc_bit_width_uc(value) : \
     sizeof(value) == 2 ? stdc_bit_width_us(value) : \
     sizeof(value) == 4 ? stdc_bit_width_ui(value) : \
     sizeof(value) == 8 ? stdc_bit_width_ul(value) : \
     stdc_bit_width_ull(value))

/* bit_floor / bit_ceil return the type of their argument (§7.18.15/16).
   With C23 typeof (c23cc, gcc, clang >= 16) cast the 64-bit result back to
   the exact argument type, as glibc does; the truncation of a power of two
   to a narrower type yields exactly 0 in the not-representable case.
   The bundled clang 15 lacks typeof: dispatch to the width-exact function. */
#if defined(__c23cc__) || !defined(__clang__) || __clang_major__ >= 16
# define stdc_bit_floor(value) ((typeof(value)) stdc_bit_floor_ull(value))
# define stdc_bit_ceil(value) ((typeof(value)) stdc_bit_ceil_ull(value))
#else
# define stdc_bit_floor(value) \
    (sizeof(value) == 1 ? stdc_bit_floor_uc(value) : \
     sizeof(value) == 2 ? stdc_bit_floor_us(value) : \
     sizeof(value) == 4 ? stdc_bit_floor_ui(value) : \
     sizeof(value) == 8 ? stdc_bit_floor_ul(value) : \
     stdc_bit_floor_ull(value))
# define stdc_bit_ceil(value) \
    (sizeof(value) == 1 ? stdc_bit_ceil_uc(value) : \
     sizeof(value) == 2 ? stdc_bit_ceil_us(value) : \
     sizeof(value) == 4 ? stdc_bit_ceil_ui(value) : \
     sizeof(value) == 8 ? stdc_bit_ceil_ul(value) : \
     stdc_bit_ceil_ull(value))
#endif

#endif /* _STDBIT_H */
