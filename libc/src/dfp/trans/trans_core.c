/* trans_core.c — multi-precision elementary functions for the decimal
 * <math.h> approximations (PH3-DFP-TRANS).
 *
 * All functions take exact mpd_t arguments and produce results good to
 * (prec + MPD_GUARD) digits; see trans_core.h.  Series stop when the next
 * term is negligible relative to the partial sum (dexp-based), which for
 * prec <= MPD_MAX_PREC costs at most a few hundred terms.
 */
#include <stdint.h>
#include "trans_core.h"

#define MPD_MAX_PREC 1100
#define WP(p) ((p) + MPD_GUARD)
#define MPD_EXACT_PREC (MPD_CAP - MPD_GUARD - 2)

static void mul_u(mpd_t *r, const mpd_t *a, unsigned v, int prec)
{
	mpd_t t;

	mpd_set_ui(&t, v);
	mpd_mul(r, a, &t, prec);
}

static int is_ui(const mpd_t *a, unsigned v)
{
	mpd_t t;

	mpd_set_ui(&t, v);
	return mpd_cmp(a, &t) == 0;
}

/* is term t negligible vs partial sum s at working precision prec? */
static int negl(const mpd_t *t, const mpd_t *s, int prec)
{
	if (t->n == 0)
		return 1;
	return mpd_is_zero(s) || mpd_dexp(t) < mpd_dexp(s) - (prec + MPD_GUARD + 4);
}

/* ------------------------------------------------------------------ */
/* integer helpers                                                     */
/* ------------------------------------------------------------------ */

/* truncate a to long long (|a| < 1e18 expected; saturates otherwise).
 * The coefficient stores only a->n digits with place value 10^exp, so
 * when exp > 0 the integer part is the coefficient followed by exp
 * zero digits -- never read past a->n. */
static long long to_ll(const mpd_t *a)
{
	long long v = 0;
	int i, ni;

	if (a->n == 0)
		return 0;
	ni = (int)(a->exp + a->n);	/* digits at positions >= 0 */
	if (ni > 18)
		return a->sign ? -1 : 1;
	if (ni <= 0)
		return 0;
	for (i = 0; i < ni; i++)
		v = v * 10 + (i < a->n ? a->d[i] : 0);
	return a->sign ? -v : v;
}

/* a = n + f with n the nearest integer (exact mpd), |f| <= 1/2 (exact) */
static void nearest_int_frac(mpd_t *n, mpd_t *f, const mpd_t *a)
{
	mpd_t half, one;
	int i, ni;

	if (a->n == 0 || a->exp >= 0) {
		mpd_cpy(n, a);
		mpd_zero(f);
		return;
	}
	ni = a->n + (int)a->exp;
	if (ni < 0)
		ni = 0;
	n->n = ni;
	n->sign = a->sign;
	n->exp = 0;
	for (i = 0; i < ni; i++)
		n->d[i] = a->d[i];
	f->n = a->n - ni;
	f->sign = a->sign;
	f->exp = a->exp;
	for (i = 0; i < f->n; i++)
		f->d[i] = a->d[ni + i];
	if (f->n == 0) {
		f->exp = 0;
		f->sign = 0;
	} else {
		mpd_set_ui(&half, 5);
		half.exp = -1;
		if (mpd_cmp_abs(f, &half) >= 0) {
			mpd_set_ui(&one, 1);
			if (a->sign)
				mpd_sub(n, n, &one, MPD_EXACT_PREC);
			else
				mpd_add(n, n, &one, MPD_EXACT_PREC);
		}
	}
	mpd_sub(f, a, n, MPD_EXACT_PREC);
}

static long long nearest_ll(const mpd_t *a)
{
	mpd_t n, f;

	nearest_int_frac(&n, &f, a);
	return to_ll(&n);
}

/* parse "[-]d+.d+" into an mpd (hardcoded constants) */
static void parse_dec(mpd_t *r, const char *s)
{
	char dig[256];
	int nd = 0, neg = 0, frac = 0, seen_dot = 0, i, j;
	const char *p;

	if (*s == '-') {
		neg = 1;
		s++;
	}
	for (p = s; *p; p++) {
		if (*p == '.') {
			seen_dot = 1;
			continue;
		}
		if (*p < '0' || *p > '9')
			continue;
		if (nd < (int)sizeof(dig))
			dig[nd++] = *p;
		if (seen_dot)
			frac++;
	}
	i = 0;
	while (i < nd - 1 && dig[i] == '0')
		i++;
	if (i == nd || (i == nd - 1 && dig[i] == '0')) {
		mpd_zero(r);
		return;
	}
	for (j = i; j < nd; j++)
		dig[j - i] = dig[j];
	nd -= i;
	dig[nd] = 0;
	mpd_set(r, neg, dig, -frac);
}

/* ------------------------------------------------------------------ */
/* exponential                                                         */
/* ------------------------------------------------------------------ */

/* e^x for |x| <= 0.35 (Taylor) */
static void exp_series(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t s, t;
	int n, wp = WP(prec);

	mpd_set_ui(&s, 1);
	mpd_set_ui(&t, 1);
	for (n = 1;; n++) {
		mpd_mul(&t, &t, x, wp);
		mpd_div_ui(&t, &t, (unsigned)n, wp);
		mpd_add(&s, &s, &t, wp);
		if (negl(&t, &s, prec))
			break;
	}
	*r = s;
}

void mpd_exp(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t ln2, q, rr, s, t;
	long long k;

	if (mpd_is_zero(x)) {
		mpd_set_ui(r, 1);
		return;
	}
	mpd_get_ln2(&ln2, WP(prec));
	mpd_div(&q, x, &ln2, WP(prec));
	/* |q| >= 1e5 already puts 2^q (~10^30103) beyond every finite value
	 * (q > 0) or below every positive value (q < 0) of all three widths
	 * (d128 emax = 6144), so hand the encoder a saturated magnitude and
	 * let it apply overflow / underflow.  This also keeps |q| far below
	 * the 18 digits to_ll() can represent: nearest_ll() of a q that
	 * rounds up to 1e18 would otherwise saturate to +-1 and turn the
	 * range reduction into a ~1e18-term series (hang). */
	if (mpd_dexp(&q) >= 6) {
		r->n = 1;
		r->sign = 0;
		r->d[0] = 1;
		r->exp = q.sign ? -1000000L : 1000000L;
		return;
	}
	k = nearest_ll(&q);
	mpd_set_si(&t, k);
	mpd_mul(&t, &t, &ln2, WP(prec));
	mpd_sub(&rr, x, &t, WP(prec));
	exp_series(&s, &rr, prec);
	mpd_mul_2k(&s, &s, (long)k, prec);
	*r = s;
}

void mpd_expm1(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, one, s, t;
	int wp = WP(prec), n;

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp_abs(&a, &one) < 0) {
		mpd_cpy(&s, x);
		mpd_cpy(&t, x);
		for (n = 2;; n++) {
			mpd_mul(&t, &t, x, wp);
			mpd_div_ui(&t, &t, (unsigned)n, wp);
			mpd_add(&s, &s, &t, wp);
			if (negl(&t, &s, prec))
				break;
		}
		*r = s;
	} else {
		mpd_exp(r, x, prec);
		mpd_sub(r, r, &one, prec);
	}
}

/* ------------------------------------------------------------------ */
/* logarithms                                                          */
/* ------------------------------------------------------------------ */

/* ln m for m in [1,2) via atanh(y), y = (m-1)/(m+1) */
static void ln_small(mpd_t *r, const mpd_t *m, int prec)
{
	mpd_t one, two, t, u, y, y2, term, s, tt;
	int wp = WP(prec), k;

	mpd_set_ui(&one, 1);
	mpd_set_ui(&two, 2);
	mpd_sub(&t, m, &one, wp);
	mpd_add(&u, m, &one, wp);
	mpd_div(&y, &t, &u, prec);
	if (y.n == 0) {			/* m == 1 exactly: ln 1 = 0 */
		mpd_zero(r);
		return;
	}
	mpd_mul(&y2, &y, &y, wp);
	mpd_cpy(&s, &y);
	mpd_cpy(&term, &y);
	for (k = 1;; k++) {
		mpd_mul(&term, &term, &y2, wp);
		mpd_div_ui(&tt, &term, (unsigned)(2 * k + 1), wp);
		mpd_add(&s, &s, &tt, wp);	/* atanh: all terms add */
		if (mpd_dexp(&tt) < mpd_dexp(&s) - (prec + MPD_GUARD + 4))
			break;
	}
	mpd_mul(r, &s, &two, wp);
}

/* atanh(x) = x + x^3/3 + x^5/5 + ..., |x| <= 1/2 (series is odd:
 * a signed x flows through unchanged) */
static void atanh_series(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t x2, term, s, tt;
	int wp = WP(prec), k;

	mpd_mul(&x2, x, x, wp);
	mpd_cpy(&s, x);
	mpd_cpy(&term, x);
	for (k = 1;; k++) {
		mpd_mul(&term, &term, &x2, wp);
		mpd_div_ui(&tt, &term, (unsigned)(2 * k + 1), wp);
		mpd_add(&s, &s, &tt, wp);	/* all terms share x's sign */
		if (mpd_dexp(&tt) < mpd_dexp(&s) - (prec + MPD_GUARD + 4))
			break;
	}
	mpd_cpy(r, &s);
}

/* ln(1 + x); the series branch keeps tiny and negative x exact where
 * 1 + x would round to 1 at working precision */
void mpd_ln1p(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t half, one, two, t, u;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_set_ui(&two, 2);
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp_abs(x, &half) > 0) {
		mpd_add(&t, &one, x, wp);
		mpd_ln(r, &t, prec);
		return;
	}
	mpd_add(&u, &two, x, wp);		/* 2 + x, |2+x| in [1,3] */
	mpd_div(&t, x, &u, prec);		/* x / (2 + x) */
	atanh_series(r, &t, prec);
	mpd_add(r, r, r, wp);			/* 2 * atanh(x/(2+x)) */
}

/* ln x = E*ln10 + cnt*ln2 + ln m, m in [1,2) */
static void ln_decomp(mpd_t *lnm, long *E, long *cnt, const mpd_t *x, int prec)
{
	mpd_t m, two;
	long e, c = 0;
	int wp = WP(prec);

	e = mpd_dexp(x);
	mpd_cpy(&m, x);
	m.exp = x->exp - e;
	mpd_set_ui(&two, 2);
	while (mpd_cmp_abs(&m, &two) >= 0) {
		mpd_div_ui(&m, &m, 2, wp);
		c++;
	}
	ln_small(lnm, &m, prec);
	*E = e;
	*cnt = c;
}

void mpd_ln(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t lnm, t, u, v;
	long E, cnt;
	int wp = WP(prec);

	ln_decomp(&lnm, &E, &cnt, x, prec);
	mpd_get_ln10(&t, wp);
	mpd_set_si(&u, E);
	mpd_mul(&t, &u, &t, wp);
	mpd_get_ln2(&u, wp);
	mpd_set_si(&v, cnt);
	mpd_mul(&u, &v, &u, wp);
	mpd_add(r, &t, &u, wp);
	mpd_add(r, r, &lnm, wp);
}

void mpd_log10(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t lnm, t, u;
	long E, cnt;
	int wp = WP(prec);

	ln_decomp(&lnm, &E, &cnt, x, prec);
	mpd_get_ln2(&t, wp);
	mpd_set_si(&u, cnt);
	mpd_mul(&t, &u, &t, wp);
	mpd_add(&t, &t, &lnm, wp);
	mpd_get_ln10(&u, wp);
	mpd_div(r, &t, &u, prec);
	mpd_set_si(&t, E);
	mpd_add(r, r, &t, prec);
}

void mpd_log2(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t lnm, t, u, v;
	long E, cnt;
	int wp = WP(prec);

	ln_decomp(&lnm, &E, &cnt, x, prec);
	mpd_get_ln10(&t, wp);
	mpd_set_si(&u, E);
	mpd_mul(&t, &u, &t, wp);
	mpd_get_ln2(&u, wp);
	mpd_set_si(&v, cnt);
	mpd_mul(&u, &v, &u, wp);
	mpd_add(&t, &t, &u, wp);
	mpd_add(&t, &t, &lnm, wp);
	mpd_get_ln2(&u, wp);
	mpd_div(r, &t, &u, wp);
}

/* ------------------------------------------------------------------ */
/* circular trigonometry                                               */
/* ------------------------------------------------------------------ */

/* sin y for |y| <= pi/2 */
static void sin_series(mpd_t *r, const mpd_t *y, int prec)
{
	mpd_t s, t, x2;
	int n, wp = WP(prec);

	mpd_mul(&x2, y, y, wp);
	mpd_cpy(&s, y);
	mpd_cpy(&t, y);
	for (n = 1;; n++) {
		mpd_mul(&t, &t, &x2, wp);
		mpd_div_ui(&t, &t, (unsigned)(2 * n * (2 * n + 1)), wp);
		mpd_neg(&t);
		mpd_add(&s, &s, &t, wp);
		if (negl(&t, &s, prec))
			break;
	}
	*r = s;
}

/* cos y for |y| <= pi/2 */
static void cos_series(mpd_t *r, const mpd_t *y, int prec)
{
	mpd_t s, t, x2;
	int n, wp = WP(prec);

	mpd_mul(&x2, y, y, prec + MPD_GUARD);
	mpd_set_ui(&s, 1);
	mpd_set_ui(&t, 1);
	for (n = 1;; n++) {
		mpd_mul(&t, &t, &x2, wp);
		mpd_div_ui(&t, &t, (unsigned)((2 * n - 1) * (2 * n)), wp);
		mpd_neg(&t);
		mpd_add(&s, &s, &t, prec + MPD_GUARD);
		if (negl(&t, &s, prec))
			break;
	}
	*r = s;
}

/* reduce x mod 2pi:  x = y + quad*(pi/2) + 2k*pi, |y| <= pi/4 */

/* 0.75 < pi/4: arguments this small are already reduced */
static const mpd_t quarter_c = { 2, 0, -2, { 7, 5 } };

/* 2*pi to 6300 digits (integer part first).  A decimal128 argument has
 * at most 6145 digits; with K = digits(x) + prec + guard the modulus
 * P = floor(2*pi*10^K) below needs K+1 <= 6200 digits. */
static const char twopi_digits[] =
	"6283185307179586476925286766559005768394338798750211641949889184615632812572417997256069650684234135"
	"9642961730265646132941876892191011644634507188162569622349005682054038770422111192892458979098607639"
	"2885762195133186689225695129646757356633054240381829129713384692069722090865329642678721452049828254"
	"7449174013212631176349763041841925658508183430728735785180720022661061097640933042768293903883023218"
	"8661145407315191839061843722347638652235862102370961489247599254991347037715054497824558763660238982"
	"5966734672488131328617204278989279044947438140435972188740554107843435258635350476934963693533881026"
	"4001136254290527121655571542685515579218347274357442936881802449906860293099170742101584559378517847"
	"0840399122242580439217280688363196272595495426199210374144226999999967459560999021194634656321926371"
	"9004891891069381660528504461650668937007052386237634202000627567750577317506641676284123435533829460"
	"7196506980857510937462319125727764707575187503915563715561064342453613226003855753222391818432840397"
	"8761905144021309717265577318723067636559364606039040706037059379915472451988277824994435505669582630"
	"3114971448490830139190165906623372345571177815019676350927492987863851012080185540334227801969764802"
	"5716723207127415320209420363885911192397893535674898896510759549453694208095069292416093368518138982"
	"5866273540579783042095043241139320481160763003870225067648600711752804949929465278283985452085398455"
	"9356470956327201868344328243984917263006057236594911141349967701098917717385399138185442159501860591"
	"0642330689974405511920472961330998239763669595507132739614853085055725103636835149345781955545587600"
	"1632941200322904983843464344295447002828839471370963227223147051042669514836989368770466478147882866"
	"6909552483372503796713897112419843844436854510050851377534358098920330693360997725446558357217156876"
	"7655935953362908201907767572721901360128450250410234785969792168256977253891208483930570044421322372"
	"6134885572440783898900942474275739219127287438345749355293151479248277817316652919916267809560551801"
	"9893152815790253893679670519141965164524104497881545343895653696520295398180528027278887491061013640"
	"6992504903498799302862859618381318501874443392923031419716774821195771919545950997860323507856936276"
	"5373677378855483119837118504919079188620999450493616919745472893916973076734724452521982492161024877"
	"6878090248827309952556159543138287199540025923217888338973711169681270684414445165697729631691205701"
	"2033685478904534935357790504277045099909333455647972913192232709772461154912996071187269136348648225"
	"0301521389589021931921880504577594217862913382737344574978811202030066172358573618417495218356498771"
	"7801942981935197052273109956378625956964336599789744531760971512802854095511026475928290304749246872"
	"9085716889590531735642102282709471479046226854332204271939072462885904969874374220291530807180559868"
	"8074840146211570781243967748956169569793666428914277375038870128604369063820969620107412293613498385"
	"5638239587990412283932685750888128749024743638435999678203183912362935028538247949788181437298846392"
	"3135890416190293100450463207763860284187524275711913277875574166078139584154693444365125199323002843"
	"0061360768954690984052108293318504029948857014650373320042648681763814209726634692993029078115925371"
	"2201101621331759399632714947276810514291820579412828022194241256087807951903135431540084067573987201"
	"4461117526352718843746250294241065856383652372251734643158396829697658328941219150541391444183513423"
	"3445821963381830560347013425497166445743670418707931450242167158302739764182888420135020669342206282"
	"5342227398173170327966300394033030233703428753152367031130176981997971996477469105666327101529583707"
	"1786452370979264265866179714128409350518141830962833099718923274360541963988619848977915142565781184"
	"6466521945994241688671465309787647823865194927334611672082856277660640764980751797048748834058265531"
	"2361875468880614149384224038260406607603952422022008985864303216848897192753396779045736956624710531"
	"6426289915371452486688378607937285248682154645395605614637830882202089364650543240210530454422332079"
	"3331146185094221115707526933641306219793053837241129538625141172713240371162014587213197529722358209"
	"0669770069222731537350649888333607925315957543711216910593082533081706122868886371735395029132281360"
	"1400475755318268803425498940841124461077989122628142254000815709466539878162909329291761594541653366"
	"1268657175713966104716178661315148135909143275505084042299115231628005002524571882604329431019585184"
	"6198159309475225103531350271503565933290955834900225992297806092798942659242146808750379147192291780"
	"3877942622358085956571295006406397383028057416171980960218824294442635895295545244828509709080664314"
	"3706122845762751700861266435036595973244743443183215433385094974779733098989002293081256867327875800"
	"7953853134429277061347219314241836152766543328325497776015738512058045694420806344237216408380008459"
	"3234239275584267515022991900313209926372589453094728504616354073503181347004701456708113408077348702"
	"7244449543178300990619688978666192681756153865198795610838682894754883685262597216199777374826520944"
	"3139032479317291460432631963863903347076259483354589573448458493087336019613538564765613799280096487"
	"0807402832629931795881848647579381413955884472501644337791476759724600318755294330245787157203176323"
	"5115659470466892085630252544074686293063955548320639813310837527958586688390430826837989708894691347"
	"6632499868382636296185555420772775468635441509130906441554184240381033219256098185272039519765632266"
	"4633327305723865337267212547135260708955256070090155447109421171909740558162871248029034361249287253"
	"5891225506362681566606725084655678899507648744116706229542398521276266935537593919406196678261542197"
	"4081718267492828856455452693189409491756955744038554305614635358154143144268894612114014669848738622"
	"7670098632625680850243851303596138822705602629402609563287577037058185709040233167868393124269828683"
	"1912517317311411053809930419716067701444852965879457169566326115555121377752892496493715852079070554"
	"6960609605801175215165020949418328792272535208985125484084166417132238125090867442630719169013754492"
	"0580323753359048123268504515439085832598386129107559828074680865750525777927991758951458349285271491"
	"0508158182902714222738821823878650382152041650405237597063775411685945183355626299398018038423394347"
	"4556953694537216980067540484858330260100103366467287007790340597878446690344402762561393002356881749";

/* little-endian base-1e9 bignum helpers, only for the reduction below */
#define BN_BASE 1000000000u
#define BN_LIMBS 704

static int bn_cmp(const uint32_t *a, int na, const uint32_t *b, int nb)
{
	int i;

	if (na != nb)
		return na > nb ? 1 : -1;
	for (i = na - 1; i >= 0; i--)
		if (a[i] != b[i])
			return a[i] > b[i] ? 1 : -1;
	return 0;
}

/* a -= b (caller guarantees a >= b); returns the new length of a */
static int bn_sub(uint32_t *a, int na, const uint32_t *b, int nb)
{
	int64_t borrow = 0;
	int i, j;

	for (i = 0; i < na; i++) {
		int64_t t = (int64_t)a[i] - (i < nb ? (int64_t)b[i] : 0) - borrow;

		if (t < 0) {
			t += (int64_t)BN_BASE;
			borrow = 1;
		} else {
			borrow = 0;
		}
		a[i] = (uint32_t)t;
	}
	for (j = na - 1; j > 0 && a[j] == 0; j--)
		;
	return j + 1;
}

/* a = a * 10 + d (d < 10) */
static void bn_mul10_add(uint32_t *a, int *na, unsigned d)
{
	uint64_t carry = d;
	int i;

	for (i = 0; i < *na; i++) {
		uint64_t t = (uint64_t)a[i] * 10 + carry;

		a[i] = (uint32_t)(t % BN_BASE);
		carry = t / BN_BASE;
	}
	while (carry) {
		a[(*na)++] = (uint32_t)(carry % BN_BASE);
		carry /= BN_BASE;
	}
}

/* decimal string of a bignum; returns its length */
static int bn_to_str(const uint32_t *a, int na, char *s)
{
	char tmp[12];
	int pos = 0, t = 0, i, j;
	uint32_t v = a[na - 1];

	if (v == 0 && na == 1) {
		s[pos++] = '0';
	} else {
		while (v) {
			tmp[t++] = (char)('0' + v % 10);
			v /= 10;
		}
		while (t > 0)
			s[pos++] = tmp[--t];
	}
	for (i = na - 2; i >= 0; i--) {
		v = a[i];
		for (j = 8; j >= 0; j--) {
			s[pos + j] = (char)('0' + v % 10);
			v /= 10;
		}
		pos += 9;
	}
	s[pos] = 0;
	return pos;
}

/* x = D*10^E with E = x->exp > 0 too large for the direct budget:
 * Payne-Hanek style reduction.  With K = digits(x) + prec + guard,
 * P = floor(2*pi*10^K) is an integer and
 *	X*10^K = m*P + R,   X*10^K = m*(2*pi*10^K) + rho*10^K
 * with m = floor(X/(2*pi)) < 10^digits(x), so
 *	R = rho*10^K + m*(2*pi*10^K - P)
 * and rho = R/10^K carries prec + guard correct digits; the mpd
 * coefficient cap never binds. */
static void trig_reduce_big(mpd_t *y, int *quad, const mpd_t *x, int prec)
{
	uint32_t p[BN_LIMBS], rem[BN_LIMBS];
	char rs[BN_LIMBS * 9 + 2];
	int np = 0, nr = 1, i, j, n, ml, J, qd;
	int wp = WP(prec) + 8;
	long L, K;
	mpd_t res, pih, kk, n2, f2, prod;

	L = (long)x->n + x->exp;		/* digits of X = D * 10^E */
	K = L + prec + MPD_GUARD + 8;
	if (K > (long)sizeof(twopi_digits) - 2)
		K = (long)sizeof(twopi_digits) - 2;

	/* P = the first K+1 digits of 2*pi */
	for (i = K + 1; i > 0; i -= 9) {
		int c = i < 9 ? i : 9;
		uint32_t v = 0;

		for (j = i - c; j < i; j++)
			v = v * 10 + (uint32_t)(twopi_digits[j] - '0');
		p[np++] = v;
	}

	/* R = X*10^K mod P, digit by digit (digits of X, then K zeros) */
	rem[0] = 0;
	for (i = 0; i < L + K; i++) {
		unsigned d = i < x->n ? (unsigned)x->d[i] : 0;

		bn_mul10_add(rem, &nr, d);
		while (bn_cmp(rem, nr, p, np) >= 0)
			nr = bn_sub(rem, nr, p, np);
	}

	/* rho = R * 10^-K, kept to prec + guard + 4 digits */
	J = bn_to_str(rem, nr, rs);
	n = prec + MPD_GUARD + 4;
	ml = J < n ? J : n;
	rs[ml] = 0;
	mpd_set(&res, x->sign, rs, (long)(J - ml) - K);

	mpd_get_pi(&pih, wp);
	mpd_div_ui(&pih, &pih, 2, wp);
	mpd_div(&kk, &res, &pih, wp);
	nearest_int_frac(&n2, &f2, &kk);
	qd = (int)to_ll(&n2);
	qd %= 4;
	if (qd < 0)
		qd += 4;
	*quad = qd;
	mpd_mul(&prod, &n2, &pih, wp);
	mpd_sub(y, &res, &prod, wp);
}

static void trig_reduce(mpd_t *y, int *quad, const mpd_t *x, int prec)
{
	mpd_t tp, q, n, f, prod, pih, kk, n2, f2, two;
	int p2, wp2, wp = WP(prec), k;
	long e;

	if (mpd_cmp_abs(x, &quarter_c) <= 0) {
		mpd_cpy(y, x);
		*quad = 0;
		return;
	}
	e = mpd_dexp(x);
	if (e < 0)
		e = -e;
	p2 = (int)(prec + e + 20);
	if (p2 > MPD_MAX_PREC) {
		/* the direct budget cannot hold the integer part of
		 * x/(2*pi): reduce mod 2*pi with modular exponentiation */
		trig_reduce_big(y, quad, x, prec);
		return;
	}
	wp2 = p2 + MPD_GUARD;

	mpd_set_ui(&two, 2);
	mpd_get_pi(&tp, p2);
	mpd_mul(&tp, &tp, &two, wp2);		/* 2*pi */
	mpd_div(&q, x, &tp, wp2);
	nearest_int_frac(&n, &f, &q);
	mpd_mul(&prod, &n, &tp, wp2);
	mpd_sub(y, x, &prod, wp2);

	mpd_get_pi(&pih, prec);
	mpd_div_ui(&pih, &pih, 2, wp);		/* pi/2 */
	mpd_div(&kk, y, &pih, wp);
	nearest_int_frac(&n2, &f2, &kk);
	k = (int)to_ll(&n2);
	k %= 4;
	if (k < 0)
		k += 4;
	*quad = k;
	mpd_mul(&prod, &n2, &pih, wp);
	mpd_sub(y, y, &prod, wp);
}

void mpd_sin(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t y;
	int quad;

	trig_reduce(&y, &quad, x, prec);
	switch (quad) {
	case 0:
		sin_series(r, &y, prec);
		break;
	case 1:
		cos_series(r, &y, prec);
		break;
	case 2:
		sin_series(r, &y, prec);
		mpd_neg(r);
		break;
	default:
		cos_series(r, &y, prec);
		mpd_neg(r);
		break;
	}
}

void mpd_cos(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t y;
	int quad;

	trig_reduce(&y, &quad, x, prec);
	switch (quad) {
	case 0:
		cos_series(r, &y, prec);
		break;
	case 1:
		sin_series(r, &y, prec);
		mpd_neg(r);
		break;
	case 2:
		cos_series(r, &y, prec);
		mpd_neg(r);
		break;
	default:
		sin_series(r, &y, prec);
		break;
	}
}

void mpd_tan(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t y, s, c;
	int quad;

	trig_reduce(&y, &quad, x, prec);
	if (quad == 0 || quad == 2) {
		sin_series(&s, &y, prec);
		cos_series(&c, &y, prec);
		mpd_div(r, &s, &c, prec);
	} else {
		cos_series(&c, &y, prec);
		sin_series(&s, &y, prec);
		mpd_div(r, &c, &s, prec);
		mpd_neg(r);
	}
}


/* ------------------------------------------------------------------ */
/* sinpi / cospi / tanpi                                               */
/* ------------------------------------------------------------------ */

/* reduce x mod 1 to f in [0,1/2]:
 *   sin(pi*x) = *sflip * sin(pi*f),  cos(pi*x) = *cflip * cos(pi*f) */
static void pi_reduce(mpd_t *f, int *sflip, int *cflip, const mpd_t *x)
{
	mpd_t half, one;
	int p = 0, istart, nf, i;

	*sflip = 1;
	*cflip = 1;
	if (x->n == 0) {
		mpd_zero(f);
		return;
	}
	if (x->exp == 0)
		p = x->d[x->n - 1] & 1;
	else if (x->exp < 0 && x->exp + x->n - 1 >= 0)
		p = x->d[x->n - 1 + x->exp] & 1;
	istart = x->exp + x->n;		/* first digit index at position < 0 */
	if (istart < 0)
		istart = 0;
	if (istart > x->n)
		istart = x->n;
	nf = x->n - istart;
	if (nf > 0) {
		f->n = nf;
		f->sign = 0;
		f->exp = x->exp;
		for (i = 0; i < nf; i++)
			f->d[i] = x->d[istart + i];
	} else {
		/* integer argument: sin = +0, cos = (-1)^p */
		mpd_zero(f);
		*cflip = (p ? -1 : 1);
		return;
	}

	*cflip = (p ? -1 : 1);
	*sflip = (p ? -1 : 1) * (x->sign ? -1 : 1);
	*cflip = (p ? -1 : 1);
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp(f, &half) > 0) {
		mpd_set_ui(&one, 1);
		mpd_sub(f, &one, f, MPD_EXACT_PREC);
		*cflip = -*cflip;
	}
}

void mpd_sinpi(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t f, t, half;
	int sf, cf;

	pi_reduce(&f, &sf, &cf, x);
	if (mpd_is_zero(&f)) {
		mpd_zero(r);
		return;
	}
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp(&f, &half) == 0) {
		mpd_set_ui(r, 1);	/* sin(pi*(n+1/2)) = +-1 */
		if (sf < 0)
			mpd_neg(r);
		return;
	}
	mpd_get_pi(&t, prec);
	mpd_mul(&t, &t, &f, WP(prec));
	sin_series(r, &t, prec);
	if (sf < 0)
		mpd_neg(r);
}

int mpd_cospi(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t f, t, z, d2, half, s;
	int sf, cf, wp, wp2, e2, i;

	pi_reduce(&f, &sf, &cf, x);
	if (mpd_is_zero(&f)) {
		mpd_set_ui(r, 1);
		if (cf < 0)
			mpd_neg(r);		/* cos(pi*odd) = -1 */
		return 0;
	}
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp(&f, &half) == 0) {
		mpd_zero(r);		/* cos(pi*(n+1/2)) = 0 exactly */
		return 0;
	}
	wp = WP(prec);
	mpd_get_pi(&t, prec);
	mpd_mul(&t, &t, &f, wp);		/* z = pi*f */
	mpd_mul(&z, &t, &t, wp);		/* z^2 */
	mpd_div_ui(&d2, &z, 2, wp);		/* delta = z^2/2 */
	if (mpd_dexp(&d2) <= -(prec + 2)) {
		/* cos(pi*f) = 1 - delta + O(delta^2): delta is below the
		 * half-ulp of 1.000...0 at prec digits, so the correctly
		 * rounded result is 1.000...0.  Compute 1 - delta at
		 * extended precision so the round to prec digits stays
		 * inexact; when even the coefficient budget cannot reach
		 * delta, build the p-digit 1.000...0 cohort directly. */
		e2 = -mpd_dexp(&d2);
		wp2 = prec + e2 + MPD_GUARD + 2;
		if (wp2 > MPD_MAX_PREC) {
			r->sign = 0;
			r->exp = -(prec - 1);
			r->n = prec;
			r->d[0] = 1;
			for (i = 1; i < prec; i++)
				r->d[i] = 0;
			return 1;
		}
		mpd_set_ui(&s, 1);
		mpd_sub(&s, &s, &d2, wp2);
		*r = s;
		return 0;
	}
	cos_series(r, &t, prec);
	if (cf < 0)
		mpd_neg(r);
	return 0;
}

void mpd_tanpi(mpd_t *r, const mpd_t *x, int prec, int *pole)
{
	mpd_t f, s, c, t, half;
	int sf, cf;

	*pole = 0;
	pi_reduce(&f, &sf, &cf, x);
	if (mpd_is_zero(&f))
		return;			/* tan(pi*integer) = +0 */
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp(&f, &half) == 0) {
		*pole = 1;
		mpd_zero(r);
		r->sign = (sf < 0) ? 1 : 0;	/* sign of sin(pi x) */
		return;
	}
	{
		mpd_t quarter;

		mpd_set_ui(&quarter, 25);
		quarter.exp = -2;
		if (mpd_cmp(&f, &quarter) == 0) {
			mpd_set_ui(r, 1);	/* tan(pi/4 + pi/2 * k) = +-1 */
			if (sf * cf < 0)
				mpd_neg(r);
			return;
		}
	}
	mpd_get_pi(&t, prec);
	mpd_mul(&t, &t, &f, WP(prec));
	sin_series(&s, &t, prec);
	cos_series(&c, &t, prec);
	mpd_div(r, &s, &c, prec);
	if (sf * cf < 0)
		mpd_neg(r);
}

/* ------------------------------------------------------------------ */
/* inverse circular trigonometry                                       */
/* ------------------------------------------------------------------ */

/* atan t for |t| <= 0.42 */
static void atan_series(mpd_t *r, const mpd_t *t0, int prec)
{
	mpd_t s, term, t2, u;
	int k, wp = WP(prec);

	mpd_mul(&t2, t0, t0, wp);
	mpd_cpy(&s, t0);
	mpd_cpy(&term, t0);
	for (k = 1;; k++) {
		mpd_mul(&term, &term, &t2, wp);
		mpd_div_ui(&u, &term, (unsigned)(2 * k + 1), wp);
		if (k & 1)
			mpd_sub(&s, &s, &u, wp);
		else
			mpd_add(&s, &s, &u, wp);
		if (negl(&u, &s, prec))
			break;
	}
	*r = s;
}

/* atan a for 0 <= a <= 1: 2*atan(a/(1+sqrt(1+a^2))) */
static void atan_core(mpd_t *r, const mpd_t *a, int prec)
{
	mpd_t u, v, t, s, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_mul(&u, a, a, wp);
	mpd_add(&u, &u, &one, wp);
	mpd_sqrt(&v, &u, wp);
	mpd_add(&v, &v, &one, wp);
	mpd_div(&t, a, &v, prec);
	atan_series(&s, &t, prec);
	mpd_add(r, &s, &s, prec);
}

void mpd_atan(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, t, one, pih;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp(&a, &one) > 0) {
		mpd_div(&t, &one, &a, prec);
		atan_core(&t, &t, prec);
		mpd_get_pi(&pih, prec);
		mpd_div_ui(&pih, &pih, 2, wp);
		mpd_sub(r, &pih, &t, prec);
	} else {
		atan_core(r, &a, prec);
	}
	if (x->sign)
		mpd_neg(r);
}

void mpd_asin(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, d, s, t, one, pih;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_is_zero(&a)) {
		mpd_zero(r);
		return;
	}
	if (is_ui(&a, 1)) {
		mpd_get_pi(&pih, prec);
		mpd_div_ui(&pih, &pih, 2, wp);
		mpd_cpy(r, &pih);
		r->sign = x->sign;
		return;
	}
	mpd_mul(&d, &a, &a, wp);
	mpd_sub(&d, &one, &d, wp);
	mpd_sqrt(&s, &d, wp);
	mpd_div(&t, &a, &s, prec);
	atan_core(r, &t, prec);
	r->sign = x->sign;
}

void mpd_acos(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t t, pih;
	int wp = WP(prec);

	mpd_asin(&t, x, prec);
	mpd_get_pi(&pih, prec);
	mpd_div_ui(&pih, &pih, 2, wp);
	mpd_sub(r, &pih, &t, prec);
}

void mpd_atan2(mpd_t *r, const mpd_t *y, const mpd_t *x, int prec)
{
	mpd_t t, p;
	int wp = WP(prec);

	mpd_div(&t, y, x, prec);
	mpd_atan(r, &t, prec);
	if (x->sign) {
		mpd_get_pi(&p, prec);
		if (y->sign)
			mpd_sub(r, r, &p, prec);
		else
			mpd_add(r, r, &p, prec);
	}
}

/* ------------------------------------------------------------------ */
/* hyperbolic functions                                                */
/* ------------------------------------------------------------------ */

/* sinh y for |y| < 1 */
static void sinh_series(mpd_t *r, const mpd_t *y, int prec)
{
	mpd_t s, t, x2;
	int n, wp = WP(prec);

	mpd_mul(&x2, y, y, wp);
	mpd_cpy(&s, y);
	mpd_cpy(&t, y);
	for (int n2 = 1;; n2++) {
		mpd_mul(&t, &t, &x2, wp);
		mpd_div_ui(&t, &t, (unsigned)(2 * n2 * (2 * n2 + 1)), wp);
		mpd_add(&s, &s, &t, wp);
		if (negl(&t, &s, prec))
			break;
	}
	*r = s;
}

/* cosh y for |y| < 1 */
static void cosh_series(mpd_t *r, const mpd_t *y, int prec)
{
	mpd_t s, t, x2;
	int n, wp = WP(prec);

	mpd_mul(&x2, y, y, wp);
	mpd_set_ui(&s, 1);
	mpd_set_ui(&t, 1);
	for (int n2 = 1;; n2++) {
		mpd_mul(&t, &t, &x2, wp);
		mpd_div_ui(&t, &t, (unsigned)((2 * n2 - 1) * (2 * n2)), wp);
		mpd_add(&s, &s, &t, wp);
		if (negl(&t, &s, prec))
			break;
	}
	*r = s;
}

void mpd_sinh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, t, u, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp_abs(&a, &one) < 0) {
		sinh_series(r, &a, prec);
	} else {
		mpd_exp(&t, &a, wp);
		mpd_set_ui(&one, 1);
		mpd_div(&u, &one, &t, wp);
		mpd_sub(&t, &t, &u, wp);
		mpd_div_ui(r, &t, 2, wp);
	}
	r->sign = x->sign;
}

void mpd_cosh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, t, u, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp_abs(&a, &one) < 0) {
		cosh_series(r, &a, prec);
	} else {
		mpd_exp(&t, &a, wp);
		mpd_set_ui(&one, 1);
		mpd_div(&u, &one, &t, wp);
		mpd_add(&t, &t, &u, wp);
		mpd_div_ui(r, &t, 2, wp);
	}
}

void mpd_tanh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, t, u, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp_abs(&a, &one) < 0) {
		sinh_series(&t, &a, wp);
		cosh_series(&u, &a, wp);
		mpd_div(r, &t, &u, prec);
	} else {
		mpd_mul_2k(&t, &a, 1, wp);	/* 2|x| */
		mpd_exp(&t, &t, wp);
		mpd_set_ui(&one, 1);
		mpd_add(&u, &t, &one, wp);
		mpd_sub(&t, &t, &one, wp);
		mpd_div(r, &t, &u, prec);
	}
	r->sign = x->sign;
}

void mpd_asinh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, t, u, one;
	int wp = WP(prec);

	mpd_t half;

	mpd_set_ui(&one, 1);
	mpd_set_ui(&half, 5);
	half.exp = -1;
	mpd_cpy(&a, x);
	a.sign = 0;
	if (mpd_cmp_abs(&a, &half) <= 0) {
		/* 2*atanh(a/(sqrt(a^2+1)+1)): exact for tiny a where the
		 * ln(1 + ...) form collapses to ln 1 = 0 */
		mpd_mul(&t, &a, &a, wp);
		mpd_add(&u, &t, &one, wp);
		mpd_sqrt(&u, &u, wp);
		mpd_add(&u, &u, &one, wp);
		mpd_div(&t, &a, &u, wp);
		atanh_series(&t, &t, prec);
		mpd_add(r, &t, &t, wp);
		r->sign = x->sign;
		return;
	}
	/* u = 1 + a + a^2/(sqrt(a^2+1)+1) */
	mpd_mul(&t, &a, &a, wp);
	mpd_add(&u, &t, &one, wp);
	mpd_sqrt(&u, &u, wp);
	mpd_add(&u, &u, &one, wp);
	mpd_div(&t, &t, &u, wp);
	mpd_add(&t, &t, &a, wp);
	mpd_add(&t, &t, &one, wp);
	mpd_ln(r, &t, prec);
	r->sign = x->sign;
}

void mpd_acosh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t t, u, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_sub(&t, x, &one, wp);		/* x - 1 */
	mpd_add(&u, x, &one, wp);		/* x + 1 */
	mpd_mul(&t, &t, &u, wp);
	mpd_sqrt(&t, &t, wp);
	mpd_add(&t, &t, x, wp);
	mpd_ln(r, &t, prec);
}

void mpd_atanh(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t t, u, one, half;
	int wp = prec + MPD_GUARD;

	mpd_set_ui(&one, 1);
	mpd_set_ui(&half, 5);
	half.exp = -1;
	if (mpd_cmp_abs(x, &half) <= 0) {
		atanh_series(r, x, prec);	/* odd series: sign flows through */
		return;
	}
	mpd_add(&t, x, &one, wp);		/* 1 + x */
	mpd_sub(&u, &one, x, wp);		/* 1 - x */
	mpd_div(&t, &t, &u, wp);
	mpd_ln(r, &t, prec);
	mpd_div_ui(r, r, 2, wp);
}

/* ------------------------------------------------------------------ */
/* power / roots (x > 0 paths; sign logic lives in trans_wid.c)        */
/* ------------------------------------------------------------------ */

void mpd_pow(mpd_t *r, const mpd_t *x, const mpd_t *y, int prec)
{
	mpd_t lx, t;

	mpd_ln(&lx, x, prec);
	mpd_mul(&t, &lx, y, prec);
	mpd_exp(r, &t, prec);
}

void mpd_pown(mpd_t *r, const mpd_t *x, long long n, int prec)
{
	mpd_t b, t, lx, one;
	int wp = WP(prec), neg = 0;

	if (n == 0) {
		mpd_set_ui(r, 1);
		return;
	}
	if (n > 65536 || n < -65536) {
		/* exp(n*ln x) handles any signed n directly; negating
		 * n here would overflow for LLONG_MIN */
		mpd_ln(&lx, x, prec);
		mpd_set_si(&t, n);
		mpd_mul(&t, &lx, &t, prec);
		mpd_exp(r, &t, prec);
		return;
	}
	if (n < 0) {
		neg = 1;
		n = -n;
	}
	mpd_cpy(&b, x);
	mpd_set_ui(&t, 1);
	while (n) {
		if (n & 1)
			mpd_mul(&t, &t, &b, wp);
		n >>= 1;
		if (n)
			mpd_mul(&b, &b, &b, wp);
	}
	mpd_cpy(r, &t);
	mpd_set_ui(&one, 1);
	if (neg)
		mpd_div(r, &one, r, prec);
}

void mpd_rootn(mpd_t *r, const mpd_t *x, long long k, int prec)
{
	mpd_t lx, kk, t;

	if (k == 1) {
		mpd_cpy(r, x);
		return;
	}
	if (k == 2) {
		mpd_sqrt(r, x, prec);
		return;
	}
	mpd_ln(&lx, x, prec);
	mpd_set_si(&kk, k);	/* signed: k may be negative (rootn) */
	mpd_div(&t, &lx, &kk, prec);
	mpd_exp(r, &t, prec);
}

/* ------------------------------------------------------------------ */
/* error functions                                                     */
/* ------------------------------------------------------------------ */

/* erf(x) = 2/sqrt(pi) * sum (-1)^k x^(2k+1) / (k! (2k+1)) */
static void erf_series(mpd_t *r, const mpd_t *a, int prec)
{
	mpd_t s, t, x2, v, pi;
	int k, wp = WP(prec);

	mpd_get_pi(&pi, wp);
	mpd_mul(&x2, a, a, wp);
	s = *a;
	t = *a;
	for (k = 1;; k++) {
		mpd_mul(&t, &t, &x2, wp);
		mul_u(&t, &t, (unsigned)(2 * k - 1), wp);
		mpd_div_ui(&t, &t, (unsigned)(k * (2 * k + 1)), wp);
		mpd_neg(&t);
		mpd_add(&s, &s, &t, wp);
		if (negl(&t, &s, prec))
			break;
	}
	mul_u(&s, &s, 2, wp);
	mpd_sqrt(&v, &pi, wp);
	mpd_div(r, &s, &v, prec);
}

/* erfc(z) for z >= 1: Q(1/2, z^2) continued fraction,
 * erfc(z) = z * exp(-z^2) * h / sqrt(pi) */
static void erfc_gcf(mpd_t *r, const mpd_t *a, int prec)
{
	mpd_t z2, b, c, d, h, del, an, ti, u, v, half, one, tiny, dm1;
	int wp = WP(prec), i;

	mpd_set_ui(&half, 5);
	half.exp = -1;
	mpd_set_ui(&one, 1);
	mpd_set_ui(&tiny, 1);
	tiny.exp = -500;
	mpd_mul(&z2, a, a, wp);
	mpd_add(&b, &z2, &half, wp);
	mpd_set_ui(&c, 1);
	c.exp = 500;	/* huge: an/c ~ 0 on the first pass */
	mpd_div(&d, &one, &b, wp);
	mpd_cpy(&h, &d);
	for (i = 1; i < 1000; i++) {
		mpd_set_si(&ti, (long long)i);
		mpd_sub(&u, &half, &ti, wp);
		mpd_mul(&an, &ti, &u, wp);
		mpd_set_ui(&u, 2);
		mpd_add(&b, &b, &u, wp);
		mpd_mul(&d, &an, &d, wp);
		mpd_add(&d, &d, &b, wp);
		if (mpd_dexp(&d) < -500)
			mpd_cpy(&d, &tiny);
		mpd_div(&c, &an, &c, wp);
		mpd_add(&c, &b, &c, wp);
		if (mpd_dexp(&c) < -500)
			mpd_cpy(&c, &tiny);
		mpd_div(&d, &one, &d, wp);
		mpd_mul(&del, &d, &c, wp);
		mpd_mul(&h, &h, &del, wp);
		mpd_sub(&dm1, &del, &one, wp);
		if (mpd_dexp(&dm1) < -(prec + 5))
			break;
	}
	u = z2;
	mpd_neg(&u);
	mpd_exp(&v, &u, prec);
	mpd_mul(&h, &h, &v, wp);
	mpd_mul(&h, &h, a, wp);
	mpd_get_pi(&u, wp);
	mpd_sqrt(&v, &u, wp);
	mpd_div(r, &h, &v, prec);
}

/* erf(x) for any x */
void mpd_erf(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, e, one;
	int wp = WP(prec);

	mpd_t two;

	mpd_set_ui(&one, 1);
	mpd_set_ui(&two, 2);
	a = *x;
	a.sign = 0;
	/* series up to |x| < 2: it still converges quickly there (term
	 * ratio ~ x^2/k) and avoids the slow continued fraction near 1 */
	if (mpd_cmp_abs(&a, &two) < 0) {
		erf_series(r, &a, prec);
		r->sign = x->sign;
	} else {
		erfc_gcf(&e, &a, prec);
		mpd_sub(&e, &one, &e, wp);
		*r = e;
		r->sign = x->sign;
	}
}

/* ------------------------------------------------------------------ */
/* gamma function                                                      */
/* ------------------------------------------------------------------ */

/* ln Gamma(z) for z >= 500 via Stirling:
 * (z-1/2)ln z - z + ln(2pi)/2 + sum_k B_2k/(2k(2k-1) z^(2k-1)) */
static const char *stirling_c[45] = {
	"0.08333333333333333333333333333333333333333333333333333333333333333333333333333333",
	"-0.00277777777777777777777777777777777777777777777777777777777777777777777777777777",
	"0.00079365079365079365079365079365079365079365079365079365079365079365079365079365",
	"-0.00059523809523809523809523809523809523809523809523809523809523809523809523809523",
	"0.00084175084175084175084175084175084175084175084175084175084175084175084175084175",
	"-0.00191752691752691752691752691752691752691752691752691752691752691752691752691752",
	"0.00641025641025641025641025641025641025641025641025641025641025641025641025641025",
	"-0.02955065359477124183006535947712418300653594771241830065359477124183006535947712",
	"0.17964437236883057316493849001588939669435025472177174963552672531000704375317378",
	"-1.39243221690590111642743221690590111642743221690590111642743221690590111642743221",
	"13.40286404416839199447895100069013112491373360938578329882677708764665286404416839",
	"-156.84828462600201730636513245208897382810426288687158252375643679991506078462600201",
	"2193.10333333333333333333333333333333333333333333333333333333333333333333333333333333",
	"-36108.77125372498935717326521924223073648361004682843763303533418475947211579395487441",
	"691472.26885131306710839525077567346755333407168779805042318946657100160993375676356766",
	"-15238221.53940741619228336495888678051865907653383934218848829854522454142947501581277672",
	"382900751.39141414141414141414141414141414141414141414141414141414141414141414141414141414",
	"-10882266035.78439108901514916552510537472943487981081966044372059409653394615800630838224823",
	"347320283765.00225225225225225225225225225225225225225225225225225225225225225225225225225225",
	"-12369602142269.27445425171034927132488108097864195425171034927132488108097864195425171034927132",
	"488788064793079.33507581516251802290210847053890567382180703629532735763997412162066566085689333",
	"-21320333960919373.89697505898213683855746545331985170205594876980114593865857768790023592854735422",
	"1021775296525700077.56528762805358550039401103230890464933018124507486209613869188337273443656422379",
	"-53575472173300203610.82770919196920448484904054365881649986781401049235842727707558746357244479897796",
	"3061578263704883415043.15105132962275819418676561533704390847247990105132962275819418676561533704390847",
	"-189999174263992040502937.14293069429029473424589961770871870760882969540017264767542237020594401282525588",
	"12763374033828834149234951.37769782597654163360882990144823974681637707125956050153335820333503219964656575",
	"-925284717612041630723024234.83476227795193312434691745036572622779519331243469174503657262277951933124346917",
	"72188225951856102978360501873.01637922489840420259688769947467538903756566557637030429180295371196352463078600",
	"-6045183405995856967743148238754.54728606614439596719620740630160809601335195362210034744520130245555766981969600",
	"542067047157009454519347781482610.00136612021857923497267759562841530054644808743169398907103825136612021857923497",
	"-51929578153140819467001947643918576.84699706271397447868036103330220977279800809212573918456271397447868036103330220",
	"5303658855119700596654839243069758643.69929263540554909795662553611937129133754701567809938997479555558724929263540554",
	"-576332534816496401389443585078099255519.07375621890547263681592039800995024875621890547263681592039800995024875621890547",
	"66511557148484539375165201458105559510397.39359454928958909363073478199014022651499687629510042247335572503974218609858536",
	"-8137378358136680538716172632093575691840689.16497387926236794500449973301502084872821186884369150278956629678117944413627669",
	"1053696695335714180375480492764181018964837337.50114155251141552511415525114155251141552511415525114155251141552511415525114155",
	"-144181805999622062618053778015118128095703320636.64211111111111111111111111111111111111111111111111111111111111111111111111111111",
	"20817356522089565462424808241263562311317343264149.97918933588011345696698318759801580778072640640452575353117848597052937016770651",
	"-3167022663488666182741349556774256134291806983042075.30303915446163870695770519608668637962356067072482814451105317930590799849648804",
	"507000646121113734317926481531748765676296280445556213.07319401061034260498785264514849521542961971342158758490753136000793296643363577",
	"-85299728203005518816208400522162278887807044700382824140.08954544637488349557384087071170839857684843309550869312196669972371242338268191",
	"15064172809340598576695117360379879076101930840250545639808.41274509803921568627450980392156862745098039215686274509803921568627450980392156",
	"-2789349470383163687128838168631278171234756888605468810319303.85372100934551450866327136057439445071471754759324457621376577628788601953704795",
	"540935043528604150057635618718841525823362902769152423782603718.85553658062290099069252461976751860577045140483457188594442748312380711610028105",
};

static void stirling_lng(mpd_t *r, const mpd_t *z, int prec)
{
	mpd_t lz, s, t, u, v, z2, zp, c, half, two;
	int wp = WP(prec), k;

	mpd_set_ui(&half, 5);
	half.exp = -1;
	mpd_ln(&lz, z, prec);
	mpd_sub(&t, z, &half, wp);
	mpd_mul(&s, &t, &lz, prec);
	mpd_sub(&s, &s, z, prec);
	mpd_get_pi(&u, prec);
	mpd_ln(&v, &u, prec);		/* ln pi */
	mpd_get_ln2(&u, prec);
	mpd_add(&u, &u, &v, prec);
	mpd_div_ui(&u, &u, 2, prec);
	mpd_add(&s, &s, &u, prec);
	mpd_mul(&z2, z, z, wp);
	mpd_cpy(&zp, z);
	for (k = 0; k < 45; k++) {
		parse_dec(&c, stirling_c[k]);
		mpd_div(&t, &c, &zp, prec);
		mpd_add(&s, &s, &t, prec);
		if (mpd_dexp(&t) < mpd_dexp(&s) - (prec + MPD_GUARD + 4))
			break;
		if (k < 44)
			mpd_mul(&zp, &zp, &z2, wp);
	}
	mpd_cpy(r, &s);
}

/* ln Gamma(x) for x > 0 (not a pole) */
static void lngamma_pos(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t z, P, t, u, s;
	long n = 0, i;
	int wp = WP(prec);

	/* boost x up to z = 40: the 45-term Stirling series is still
	 * monotonically decreasing there (terms turn at k ~ 1.57 z) and the
	 * last term is ~1e-80, well below wp digits; a larger boost point
	 * only adds hundreds of mpd_mul's and a ln of a huge product */
	mpd_set_ui(&t, 40);
	if (mpd_cmp(x, &t) < 0) {
		n = 40 - to_ll(x);
		mpd_set_si(&t, (long long)n);
		mpd_add(&z, x, &t, wp);
	} else {
		z = *x;
	}
	stirling_lng(&s, &z, prec);
	if (n > 0) {
		mpd_set_ui(&P, 1);
		for (i = 0; i < (long)n; i++) {
			mpd_set_si(&t, (long long)i);
			mpd_add(&u, x, &t, wp);
			mpd_mul(&P, &P, &u, wp);
		}
		mpd_ln(&t, &P, prec);
		mpd_sub(r, &s, &t, prec);
	} else {
		*r = s;
	}
}

/* erfc(x) for any x */
void mpd_erfc(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, e, one, two;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	mpd_set_ui(&two, 2);
	a = *x;
	a.sign = 0;
	if (mpd_cmp_abs(&a, &two) < 0) {
		erf_series(&e, &a, prec);
		mpd_sub(r, &one, &e, wp);
		if (x->sign)
			mpd_sub(r, &two, r, wp);
	} else {
		erfc_gcf(&e, &a, prec);
		if (x->sign)
			mpd_sub(r, &two, &e, wp);
		else
			mpd_cpy(r, &e);
	}
}

void mpd_tgamma_core(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, s, u, v, pi, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	if (is_ui(x, 1) || is_ui(x, 2)) {
		mpd_set_ui(r, 1);
		return;
	}
	if (!x->sign) {
		lngamma_pos(&s, x, prec);
		mpd_exp(r, &s, prec);
		return;
	}
	/* x < 0: Gamma(x) = pi / (sin(pi x) * Gamma(1 - x)) */
	a = *x;
	a.sign = 0;
	mpd_add(&a, &one, &a, wp);
	lngamma_pos(&u, &a, prec);
	mpd_exp(&v, &u, prec);
	mpd_get_pi(&pi, wp);
	mpd_sinpi(&s, x, prec);
	mpd_mul(&u, &s, &v, wp);
	mpd_div(r, &pi, &u, prec);
}

void mpd_lgamma_core(mpd_t *r, const mpd_t *x, int prec)
{
	mpd_t a, s, u, v, pi, one;
	int wp = WP(prec);

	mpd_set_ui(&one, 1);
	if (is_ui(x, 1) || is_ui(x, 2)) {
		mpd_set_ui(r, 0);
		return;
	}
	if (!x->sign) {
		lngamma_pos(r, x, prec);
		return;
	}
	/* x < -1: lgamma(x) = ln pi - ln |sin(pi x)| - lgamma(1 - x) */
	mpd_get_pi(&pi, wp);
	mpd_ln(&v, &pi, prec);
	mpd_sinpi(&s, x, prec);
	s.sign = 0;
	mpd_ln(&u, &s, prec);
	mpd_sub(r, &v, &u, wp);
	a = *x;
	a.sign = 0;
	mpd_add(&a, &one, &a, wp);
	lngamma_pos(&u, &a, prec);
	mpd_sub(r, r, &u, prec);
}
