/* trans_mpd.h — multi-precision decimal arithmetic for the approximated
 * decimal <math.h> functions (PH3-DFP-TRANS).
 *
 * A number is (sign, digits, exp): value = sign * D * 10^exp where D is the
 * integer spelled by d[0..n-1] (d[0] != 0 for nonzero values, trailing zeros
 * stripped).  Zero is n == 0.  Every operation rounds its result to
 * (prec + MPD_GUARD) digits, round-half-even, so a chain of operations at
 * working precision `prec` keeps `prec` correct digits.
 *
 * The default working precision MPD_PREC gives ~150 correct digits, far more
 * than the 34 digits of _Decimal128, so a final rounding to 7/16/34 digits
 * with the thread-local decimal rounding mode is a correctly rounded result
 * for every function in this suite (argument reduction included; see
 * trans_elem.c for the per-function precision notes).
 */
#ifndef _C23_TRANS_MPD_H
#define _C23_TRANS_MPD_H

#define MPD_CAP   2080	/* digit capacity of one working number */
#define MPD_GUARD 12	/* guard digits kept beyond the working precision */
#define MPD_PREC  150	/* default working precision (digits) */

typedef struct {
	int n;			/* stored digits; 0 => zero */
	int sign;		/* 0 = +, 1 = - (meaningful only when n > 0) */
	long exp;		/* value = sign * D * 10^exp */
	unsigned char d[MPD_CAP];
} mpd_t;

/* ---- basics ------------------------------------------------------------- */
void mpd_zero(mpd_t *x);
void mpd_cpy(mpd_t *r, const mpd_t *a);
void mpd_set(mpd_t *r, int sign, const char *digits, long exp);
void mpd_set_ui(mpd_t *r, unsigned long long v);
void mpd_set_si(mpd_t *r, long long v);
int  mpd_is_zero(const mpd_t *a);
int  mpd_is_neg(const mpd_t *a);
int  mpd_cmp_abs(const mpd_t *a, const mpd_t *b);	/* magnitudes: -1/0/1 */
int  mpd_cmp(const mpd_t *a, const mpd_t *b);		/* signed: -1/0/1 */
void mpd_neg(mpd_t *x);

/* ---- arithmetic (each rounds to prec + MPD_GUARD digits) ---------------- */
void mpd_add(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec);
void mpd_sub(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec);
void mpd_mul(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec);
void mpd_div(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec);
void mpd_sqrt(mpd_t *r, const mpd_t *a, int prec);
void mpd_div_ui(mpd_t *r, const mpd_t *a, unsigned v, int prec);
void mpd_mul_2k(mpd_t *r, const mpd_t *a, long k, int prec);	/* a * 2^k */

/* ---- constants (computed to prec digits on every call) ------------------ */
void mpd_const_pi(mpd_t *r, int prec);
void mpd_const_ln2(mpd_t *r, int prec);
void mpd_const_ln10(mpd_t *r, int prec);

/* ---- constants (cached; computed once per needed precision) ------------- */
void mpd_get_pi(mpd_t *r, int prec);
void mpd_get_ln2(mpd_t *r, int prec);
void mpd_get_ln10(mpd_t *r, int prec);

/* ---- helpers ------------------------------------------------------------ */
/* Round a to prec significant digits with rounding mode m (0 half-even,
 * 1 toward -inf, 2 toward +inf, 3 toward zero, 4 ties away); the digit
 * string of the result (no sign, no leading zeros, at most prec digits,
 * trailing zeros stripped) is written to dig, its decimal exponent to *e.
 * Returns 1 if any nonzero digit was dropped (inexact), 0 if exact. */
int  mpd_round(char *dig, int cap, long *e, const mpd_t *a, int prec, int m);

/* Decimal exponent of the leading digit: value ~ d[0] * 10^(mpd_dexp(a)). */
long mpd_dexp(const mpd_t *a);

#endif /* _C23_TRANS_MPD_H */
