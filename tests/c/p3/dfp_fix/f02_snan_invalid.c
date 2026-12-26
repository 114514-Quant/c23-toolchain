// MODE: run
// ORACLE: none
// FIX-P2-MAN103: +, -, *, / with a signaling NaN operand raise FE_INVALID and return a quiet NaN
// in every decimal width (the runtime's __c23_bid128_add/sub/mul did not raise FE_INVALID).
// Expected output: IEEE 754-2008 §7.2 (invalid operation, quiet NaN result) on all 24 lines.
// GCC 13 is not an oracle here: libgcc's BID arithmetic never raises decimal exceptions.
// FEATURES: lang.c23.decimal-float lib.fenv
#include <fenv.h>
#include <stdio.h>
#include <string.h>

#define T(W, OP, SWAP)                                                                     \
	do {                                                                                   \
		volatile _Decimal##W s = __builtin_nansd##W(""), y = 2;                           \
		feclearexcept(FE_ALL_EXCEPT);                                                      \
		_Decimal##W r = SWAP ? (y OP s) : (s OP y);                                        \
		int inv = fetestexcept(FE_INVALID) != 0;                                           \
		unsigned char b[W / 8];                                                            \
		memcpy(b, &r, W / 8);                                                              \
		printf("d%d %s%s invalid=%d quiet=%d\n", W, SWAP ? "y" : "s", #OP, inv,           \
		       (b[W / 8 - 1] & 0x7e) == 0x7c);                                             \
	} while (0)

#define ALL(W) T(W, +, 0); T(W, +, 1); T(W, -, 0); T(W, -, 1); T(W, *, 0); T(W, *, 1); T(W, /, 0); T(W, /, 1)

int main(void)
{
	ALL(32);
	ALL(64);
	ALL(128);
	return 0;
}
