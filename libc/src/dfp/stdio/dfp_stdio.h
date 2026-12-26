/* dfp_stdio.h — internal interface between the printf/scanf/strtod front
 * ends and the decimal floating-point formatting/scanning helpers.
 *
 * Everything here is plain C (no _DecimalN types): the front ends must
 * also build with a host compiler that has no decimal support, so decimal
 * values cross this interface as raw BID bit strings (see dfp_bid.h).
 */
#ifndef __C23_DFP_STDIO_H
#define __C23_DFP_STDIO_H

#include <stddef.h>
#include "../dfp_bid.h"

/* ---- printf / strfrom formatting ------------------------------------
 * Format the value described by *info (a decoded BID value: sign, class,
 * coefficient digits, quantum exponent) with conversion letter conv
 * ('a', 'e', 'f' or 'g'; the uppercase variants are selected with
 * `upper`), following the C23 7.23.6.1 rules for the H/D/DD length
 * modifiers.
 *
 * prec is the precision (prec < 0 means "not specified"); alt selects
 * the '#' flag; ptype is the precision of the decimal type (7, 16 or 34)
 * and drives the %a/%A default-precision rule.
 *
 * Writes at most cap bytes (no NUL terminator is added) and returns the
 * *untruncated* body length (the caller adds sign/padding and any NUL).
 */
int __c23_dfp_format(char *out, size_t cap, const __c23_dfp_info_t *info,
                     int conv, int prec, int alt, int upper, int ptype);

/* ---- va_arg for _Decimal128 ------------------------------------------
 * _Decimal128 is a 16-byte SSE class argument; the compiler's va_arg
 * cannot be used from code compiled without decimal types, so the
 * printf front end reads the argument through the va_list structure
 * directly (x86-64 SysV ABI: xmm register save area or 16-byte aligned
 * overflow slot).
 */
void __dfp_va_arg128(void *ap, void *out);

/* ---- decimal string -> BID bits, width-dispatched (plain C) ---------- */
void __dfp_strfrom_bits(int w, const char *s, char **end, void *out);

/* ---- scanf / strtod hex subject sequences ----------------------------
 * Scan a hexadecimal floating subject sequence at s (which must start
 * with an optional sign followed by "0x"/"0X"; leading whitespace is
 * NOT skipped here).  On success stores the 64-bit mantissa (with
 * trailing zero bits normalized away), the binary exponent and the
 * sticky bit (any nonzero hex digit rounded off), and returns the total
 * number of characters consumed including the "0x" prefix and the
 * binary exponent.  Returns 0 when s does not begin a hexadecimal form
 * (no digits after the optional 0x prefix).
 */
size_t __dfp_scan_hex(const char *s, int *negp, unsigned long long *mp,
                      long *e2p, int *stickyp);

/* Render the exact decimal value of (-1)^neg * m * 2^e2 (m normalized,
 * nonzero) as a decimal string "<digits>e<exp>" suitable for
 * __c23_bidN_from_str.  buf must hold at least 16400 bytes.  Returns
 * the string length, or a negative code when the value is outside the
 * renderer's capacity: -1 = overflow (>= 1e999999), -2 = underflow
 * (< 1e-999999). */
int __dfp_render_hex(int neg, unsigned long long m, long e2, char *buf);

#endif
