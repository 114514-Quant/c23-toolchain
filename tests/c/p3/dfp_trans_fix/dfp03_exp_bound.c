/* expd across the overflow and underflow boundaries of every width. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_vals[] = {
	"221", "222", "223",
	"884", "885", "886",
	"887", "14146", "14147",
	"14148", "14149", "-230",
	"-231", "-232", "-233",
	"-915", "-916", "-917",
	"-918", "-14223", "-14224",
	"-14225", "-14226",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp, a_vals[i]);
		CASE1_64(exp, a_vals[i]);
		CASE1_128(exp, a_vals[i]);
	}
	return 0;
}
