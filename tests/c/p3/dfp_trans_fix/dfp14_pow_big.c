/* pow / pown / compoundn: huge exponents overflow or underflow
through exp(n*ln x). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_pow[] = {
	"10|1e96", "2|1e18", "2|-1e18",
	"10|-1e96", "0.5|1e18", "0.5|-1e300",
	"1e96|2", "1e300|2", "1e300|1e300",
	"2|2147483647", "2|-2147483648", "0.5|2147483647",
};

static const char *const a_powr[] = {
	"2|1e18", "0.5|1e18", "1e300|2",
	"1e300|-2", "0.5|-1e300", "10|-1e96",
};

static const char *const a_pown[] = {
	"2|2147483647", "2|-2147483648", "0.5|2147483647",
	"10|2147483647", "-2|2147483647", "-2|-2147483648",
	"2|2147483648", "1.5|2147483647", "0.5|-2147483648",
	"2|65536", "2|65537", "0.5|65537",
	"10|65536", "0.999|2147483647",
};

static const char *const a_compoundn[] = {
	"2|2000000000000000000", "0.5|2000000000000000000", "1.5|2000000000000000000",
	"0.75|2000000000000000000", "2|-2000000000000000000", "0|-2000000000000000000",
	"-1|2000000000000000000", "-1|-2000000000000000000", "-2|2000000000000000000",
	"2|0",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_pow / sizeof a_pow[0]; i++) {
		CASE2_32(pow, a_pow[i]);
		CASE2_64(pow, a_pow[i]);
		CASE2_128(pow, a_pow[i]);
	}
	for (unsigned i = 0; i < sizeof a_powr / sizeof a_powr[0]; i++) {
		CASE2_32(powr, a_powr[i]);
		CASE2_64(powr, a_powr[i]);
		CASE2_128(powr, a_powr[i]);
	}
	for (unsigned i = 0; i < sizeof a_pown / sizeof a_pown[0]; i++) {
		CASEN_32(pown, a_pown[i]);
		CASEN_64(pown, a_pown[i]);
		CASEN_128(pown, a_pown[i]);
	}
	for (unsigned i = 0; i < sizeof a_compoundn / sizeof a_compoundn[0]; i++) {
		CASEN_32(compoundn, a_compoundn[i]);
		CASEN_64(compoundn, a_compoundn[i]);
		CASEN_128(compoundn, a_compoundn[i]);
	}
	return 0;
}
