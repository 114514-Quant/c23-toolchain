/* c23_log.c — C23 log2p1 / log10p1 / logp1 (log2(1+x), log10(1+x), ln(1+x)).
 *
 * logp1 is an alias of log1p.  log2p1 = log1p(x)/ln(2) and
 * log10p1 = log1p(x)/ln(10): one extra rounding on top of log1p's
 * <= 1 ULP keeps these within ~1.5 ULP, and the quotients collapse
 * exactly (log1p(9)/ln10 = 1, log1p(1)/ln2 = 1) whenever log1p returns
 * the exactly rounded logarithm of a power of the base.  When 1+x is an
 * exact power of two (x >= 1, where the addition is exact) log2p1
 * returns the exact integer exponent, so log2p1(1) == 1, log2p1(3) == 2,
 * log2p1(7) == 3 hold bit-exactly.
 */
#include "mconf.h"

static const double Ln2 = 0x1.62e42fefa39efp-1;   /* ln(2)  */
static const double Ln10 = 0x1.26bb1bbb55516p+1;   /* ln(10) */

double logp1(double x)
{
	return log1p(x);
}

double log2p1(double x)
{
	uint64_t ip;

	if (x != x)
		return x;
	if (x == 0.0)
		return x;               /* log2p1(+-0) = +-0 */
	if (x == -1.0)
		return __math_divzero(1);  /* log2(0) = -inf */
	if (x < -1.0)
		return __math_invalid(x);   /* log2(negative) = nan: C23 §7.12.1p4 */
	if (x >= 1.0 && x < 0x1p53) {
		/* 1 + x is exact for 1 <= x < 2^53 */
		ip = asuint64(1.0 + x);
		if (!(ip & ((1ULL << 52) - 1)))
			return (double)((int)(ip >> 52) - 0x3ff);
	}
	return log1p(x) / Ln2;
}

double log10p1(double x)
{
	if (x != x)
		return x;
	if (x == 0.0)
		return x;               /* log10p1(+-0) = +-0 */
	return log1p(x) / Ln10;
}
