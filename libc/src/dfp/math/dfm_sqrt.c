#ifdef __DEC32_MANT_DIG__
/* Public entry points for sqrt and the narrowing arithmetic operations
 * (C23 7.12.14: d32addd64 ... d64sqrtd128) of the decimal <math.h>. */

#include "dfp_math.h"

/* Narrowing shims: operands decode at sbits, the result rounds at dbits. */
static void nadd(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                 dfnum_t *r)
{
	dfm_addsub(sbits, a, b, dbits, r, 0);
}

static void nsub(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                 dfnum_t *r)
{
	dfm_addsub(sbits, a, b, dbits, r, 1);
}

static void nmul(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                 dfnum_t *r)
{
	dfm_mul(sbits, a, b, r, dbits);
}

static void ndiv(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                 dfnum_t *r)
{
	dfm_div(sbits, a, b, dbits, r);
}

static void nfma(int sbits, const dfnum_t *a, const dfnum_t *b,
                 const dfnum_t *c, int dbits, dfnum_t *r)
{
	dfm_fma(sbits, a, b, c, dbits, r);
}

/* sqrt: operands decode at sbits, the result rounds at dbits. */
DFM_NARROW1(32, 32, sqrt, dfm_sqrt)
DFM_NARROW1(64, 64, sqrt, dfm_sqrt)
DFM_NARROW1(128, 128, sqrt, dfm_sqrt)
DFM_NARROW1(64, 32, d32sqrt, dfm_sqrt)
DFM_NARROW1(128, 32, d32sqrt, dfm_sqrt)
DFM_NARROW1(128, 64, d64sqrt, dfm_sqrt)

/* add/sub/mul/div narrowing. */
DFM_NARROW2(64, 32, d32add, nadd)
DFM_NARROW2(64, 32, d32sub, nsub)
DFM_NARROW2(64, 32, d32mul, nmul)
DFM_NARROW2(64, 32, d32div, ndiv)
DFM_NARROW2(128, 32, d32add, nadd)
DFM_NARROW2(128, 32, d32sub, nsub)
DFM_NARROW2(128, 32, d32mul, nmul)
DFM_NARROW2(128, 32, d32div, ndiv)
DFM_NARROW2(128, 64, d64add, nadd)
DFM_NARROW2(128, 64, d64sub, nsub)
DFM_NARROW2(128, 64, d64mul, nmul)
DFM_NARROW2(128, 64, d64div, ndiv)

/* fma narrowing. */
DFM_NARROW3(64, 32, d32fma, nfma)
DFM_NARROW3(128, 32, d32fma, nfma)
DFM_NARROW3(128, 64, d64fma, nfma)
#endif
