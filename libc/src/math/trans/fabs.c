/* fabs.c — public fabs() for the transcendental math directory.
 *
 * NOTE: the canonical fabs/fabsf/fabsl implementations belong to the
 * W2-LIBC-MATH1 task (libc/src/math/...).  They are not on main yet, but
 * the locked W1-T-MATH2 tests call fabs() directly, so the libc must
 * export the symbol for the math2 suite to link.  This file provides the
 * trivial bit-mask implementation; when MATH1 lands, either its fabs
 * replaces this one or this file should be dropped to avoid a duplicate
 * symbol (the two implementations are identical in behaviour).
 */
#include "mconf.h"

double fabs(double x)
{
	return i_fabs(x);
}
