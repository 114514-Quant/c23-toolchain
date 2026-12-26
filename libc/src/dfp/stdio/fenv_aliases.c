/* fenv_aliases.c — public <fenv.h> names for the decimal rounding mode.
 *
 * The thread-local decimal rounding mode lives in ../dfp_common.c under
 * the __c23_ implementation names; this file provides the standard
 * identifiers declared in <fenv.h>.  Plain C, no decimal types. */
#include <fenv.h>

#include "../dfp_bid.h"

int fe_dec_getround(void)
{
	return __c23_fe_dec_getround();
}

int fe_dec_setround(int round)
{
	return __c23_fe_dec_setround(round);
}
