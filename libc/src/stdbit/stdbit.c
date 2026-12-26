/* stdbit.c — <stdbit.h> bit and byte utilities. C23 §7.18.
 *
 * Plain bitwise loops: obviously correct for every width, no reliance on
 * builtin edge-case behavior (e.g. __builtin_clz(0) is undefined).  The
 * per-width public functions forward to shared helpers that take the value
 * zero-extended in unsigned long long plus the declared width, so bits above
 * the width are always 0.
 */
#include <stdbit.h>
#include <stdbool.h>

#define SB_W8 8
#define SB_W16 16
#define SB_W32 32
#define SB_W64 64

/* §7.18.3 count leading zeros */
static unsigned int sb_lz(unsigned long long v, int width) {
    unsigned int n = 0;
    int i;
    for (i = width - 1; i >= 0; i--) {
        if (v & (1ull << i)) break;
        n++;
    }
    return n;
}

/* §7.18.4 count leading ones */
static unsigned int sb_lo(unsigned long long v, int width) {
    unsigned int n = 0;
    int i;
    for (i = width - 1; i >= 0; i--) {
        if (!(v & (1ull << i))) break;
        n++;
    }
    return n;
}

/* §7.18.5 count trailing zeros */
static unsigned int sb_tz(unsigned long long v, int width) {
    unsigned int n = 0;
    int i;
    for (i = 0; i < width; i++) {
        if (v & (1ull << i)) break;
        n++;
    }
    return n;
}

/* §7.18.6 count trailing ones */
static unsigned int sb_to(unsigned long long v, int width) {
    unsigned int n = 0;
    int i;
    for (i = 0; i < width; i++) {
        if (!(v & (1ull << i))) break;
        n++;
    }
    return n;
}

/* §7.18.7 first leading zero, 1-based from the most significant bit */
static unsigned int sb_first_lz(unsigned long long v, int width) {
    int i;
    for (i = width - 1; i >= 0; i--)
        if (!(v & (1ull << i))) return (unsigned int)(width - i);
    return 0;
}

/* §7.18.8 first leading one, 1-based from the most significant bit */
static unsigned int sb_first_lo(unsigned long long v, int width) {
    int i;
    for (i = width - 1; i >= 0; i--)
        if (v & (1ull << i)) return (unsigned int)(width - i);
    return 0;
}

/* §7.18.9 first trailing zero, 1-based from the least significant bit */
static unsigned int sb_first_tz(unsigned long long v, int width) {
    int i;
    for (i = 0; i < width; i++)
        if (!(v & (1ull << i))) return (unsigned int)i + 1u;
    return 0;
}

/* §7.18.10 first trailing one, 1-based from the least significant bit */
static unsigned int sb_first_to(unsigned long long v, int width) {
    int i;
    for (i = 0; i < width; i++)
        if (v & (1ull << i)) return (unsigned int)i + 1u;
    return 0;
}

/* §7.18.11/12 count ones (popcount); zeros = width - ones */
static unsigned int sb_popcount(unsigned long long v) {
    unsigned int n = 0;
    while (v) {
        v &= v - 1ull;
        n++;
    }
    return n;
}

/* §7.18.14 bit width: position of the highest set bit + 1 */
static unsigned int sb_bw(unsigned long long v) {
    unsigned int n = 0;
    while (v) {
        v >>= 1;
        n++;
    }
    return n;
}

/* §7.18.15 bit floor: largest power of two <= value */
static unsigned long long sb_floor(unsigned long long v) {
    if (v == 0) return 0;
    return 1ull << (sb_bw(v) - 1u);
}

/* §7.18.16 bit ceiling: 2^ceil(lg v); 0 when not representable in width */
static unsigned long long sb_ceil(unsigned long long v, int width) {
    unsigned int w;
    if (v <= 1ull) return 1ull;
    w = sb_bw(v - 1ull);
    if (w >= (unsigned int)width) return 0;
    return 1ull << w;
}

/* ---- unsigned char ---- */
unsigned int stdc_leading_zeros_uc(unsigned char v) { return sb_lz(v, SB_W8); }
unsigned int stdc_leading_ones_uc(unsigned char v) { return sb_lo(v, SB_W8); }
unsigned int stdc_trailing_zeros_uc(unsigned char v) { return sb_tz(v, SB_W8); }
unsigned int stdc_trailing_ones_uc(unsigned char v) { return sb_to(v, SB_W8); }
unsigned int stdc_first_leading_zero_uc(unsigned char v) { return sb_first_lz(v, SB_W8); }
unsigned int stdc_first_leading_one_uc(unsigned char v) { return sb_first_lo(v, SB_W8); }
unsigned int stdc_first_trailing_zero_uc(unsigned char v) { return sb_first_tz(v, SB_W8); }
unsigned int stdc_first_trailing_one_uc(unsigned char v) { return sb_first_to(v, SB_W8); }
unsigned int stdc_count_zeros_uc(unsigned char v) { return SB_W8 - sb_popcount(v); }
unsigned int stdc_count_ones_uc(unsigned char v) { return sb_popcount(v); }
bool stdc_has_single_bit_uc(unsigned char v) { return v != 0 && (v & (v - 1u)) == 0; }
unsigned int stdc_bit_width_uc(unsigned char v) { return sb_bw(v); }
unsigned char stdc_bit_floor_uc(unsigned char v) { return (unsigned char)sb_floor(v); }
unsigned char stdc_bit_ceil_uc(unsigned char v) { return (unsigned char)sb_ceil(v, SB_W8); }

/* ---- unsigned short ---- */
unsigned int stdc_leading_zeros_us(unsigned short v) { return sb_lz(v, SB_W16); }
unsigned int stdc_leading_ones_us(unsigned short v) { return sb_lo(v, SB_W16); }
unsigned int stdc_trailing_zeros_us(unsigned short v) { return sb_tz(v, SB_W16); }
unsigned int stdc_trailing_ones_us(unsigned short v) { return sb_to(v, SB_W16); }
unsigned int stdc_first_leading_zero_us(unsigned short v) { return sb_first_lz(v, SB_W16); }
unsigned int stdc_first_leading_one_us(unsigned short v) { return sb_first_lo(v, SB_W16); }
unsigned int stdc_first_trailing_zero_us(unsigned short v) { return sb_first_tz(v, SB_W16); }
unsigned int stdc_first_trailing_one_us(unsigned short v) { return sb_first_to(v, SB_W16); }
unsigned int stdc_count_zeros_us(unsigned short v) { return SB_W16 - sb_popcount(v); }
unsigned int stdc_count_ones_us(unsigned short v) { return sb_popcount(v); }
bool stdc_has_single_bit_us(unsigned short v) { return v != 0 && (v & (v - 1u)) == 0; }
unsigned int stdc_bit_width_us(unsigned short v) { return sb_bw(v); }
unsigned short stdc_bit_floor_us(unsigned short v) { return (unsigned short)sb_floor(v); }
unsigned short stdc_bit_ceil_us(unsigned short v) { return (unsigned short)sb_ceil(v, SB_W16); }

/* ---- unsigned int ---- */
unsigned int stdc_leading_zeros_ui(unsigned int v) { return sb_lz(v, SB_W32); }
unsigned int stdc_leading_ones_ui(unsigned int v) { return sb_lo(v, SB_W32); }
unsigned int stdc_trailing_zeros_ui(unsigned int v) { return sb_tz(v, SB_W32); }
unsigned int stdc_trailing_ones_ui(unsigned int v) { return sb_to(v, SB_W32); }
unsigned int stdc_first_leading_zero_ui(unsigned int v) { return sb_first_lz(v, SB_W32); }
unsigned int stdc_first_leading_one_ui(unsigned int v) { return sb_first_lo(v, SB_W32); }
unsigned int stdc_first_trailing_zero_ui(unsigned int v) { return sb_first_tz(v, SB_W32); }
unsigned int stdc_first_trailing_one_ui(unsigned int v) { return sb_first_to(v, SB_W32); }
unsigned int stdc_count_zeros_ui(unsigned int v) { return SB_W32 - sb_popcount(v); }
unsigned int stdc_count_ones_ui(unsigned int v) { return sb_popcount(v); }
bool stdc_has_single_bit_ui(unsigned int v) { return v != 0 && (v & (v - 1u)) == 0; }
unsigned int stdc_bit_width_ui(unsigned int v) { return sb_bw(v); }
unsigned int stdc_bit_floor_ui(unsigned int v) { return (unsigned int)sb_floor(v); }
unsigned int stdc_bit_ceil_ui(unsigned int v) { return (unsigned int)sb_ceil(v, SB_W32); }

/* ---- unsigned long ---- */
unsigned int stdc_leading_zeros_ul(unsigned long v) { return sb_lz(v, SB_W64); }
unsigned int stdc_leading_ones_ul(unsigned long v) { return sb_lo(v, SB_W64); }
unsigned int stdc_trailing_zeros_ul(unsigned long v) { return sb_tz(v, SB_W64); }
unsigned int stdc_trailing_ones_ul(unsigned long v) { return sb_to(v, SB_W64); }
unsigned int stdc_first_leading_zero_ul(unsigned long v) { return sb_first_lz(v, SB_W64); }
unsigned int stdc_first_leading_one_ul(unsigned long v) { return sb_first_lo(v, SB_W64); }
unsigned int stdc_first_trailing_zero_ul(unsigned long v) { return sb_first_tz(v, SB_W64); }
unsigned int stdc_first_trailing_one_ul(unsigned long v) { return sb_first_to(v, SB_W64); }
unsigned int stdc_count_zeros_ul(unsigned long v) { return SB_W64 - sb_popcount(v); }
unsigned int stdc_count_ones_ul(unsigned long v) { return sb_popcount(v); }
bool stdc_has_single_bit_ul(unsigned long v) { return v != 0 && (v & (v - 1ul)) == 0; }
unsigned int stdc_bit_width_ul(unsigned long v) { return sb_bw(v); }
unsigned long stdc_bit_floor_ul(unsigned long v) { return (unsigned long)sb_floor(v); }
unsigned long stdc_bit_ceil_ul(unsigned long v) { return (unsigned long)sb_ceil(v, SB_W64); }

/* ---- unsigned long long ---- */
unsigned int stdc_leading_zeros_ull(unsigned long long v) { return sb_lz(v, SB_W64); }
unsigned int stdc_leading_ones_ull(unsigned long long v) { return sb_lo(v, SB_W64); }
unsigned int stdc_trailing_zeros_ull(unsigned long long v) { return sb_tz(v, SB_W64); }
unsigned int stdc_trailing_ones_ull(unsigned long long v) { return sb_to(v, SB_W64); }
unsigned int stdc_first_leading_zero_ull(unsigned long long v) { return sb_first_lz(v, SB_W64); }
unsigned int stdc_first_leading_one_ull(unsigned long long v) { return sb_first_lo(v, SB_W64); }
unsigned int stdc_first_trailing_zero_ull(unsigned long long v) { return sb_first_tz(v, SB_W64); }
unsigned int stdc_first_trailing_one_ull(unsigned long long v) { return sb_first_to(v, SB_W64); }
unsigned int stdc_count_zeros_ull(unsigned long long v) { return SB_W64 - sb_popcount(v); }
unsigned int stdc_count_ones_ull(unsigned long long v) { return sb_popcount(v); }
bool stdc_has_single_bit_ull(unsigned long long v) { return v != 0 && (v & (v - 1ull)) == 0; }
unsigned int stdc_bit_width_ull(unsigned long long v) { return sb_bw(v); }
unsigned long long stdc_bit_floor_ull(unsigned long long v) { return sb_floor(v); }
unsigned long long stdc_bit_ceil_ull(unsigned long long v) { return sb_ceil(v, SB_W64); }
