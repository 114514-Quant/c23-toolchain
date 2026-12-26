#!/usr/bin/env python3
"""Independent oracle for the PH3-DFP-TRANS tests (ELEC-692, U3/D3c).

Re-derives every expected line of the 17 dfp_trans test programs from the
test sources themselves (input arrays + CASE macro order) and from an
independent high-precision Decimal implementation of the decimal <math.h>
approximation functions, mirroring the engine's result-encoding path
(mpd_norm -> mpd_round -> enc_fin overflow/underflow decisions).

Usage: python3 tests/c/p3/dfp_trans/oracle.py gen-expected [files...]
       python3 tests/c/p3/dfp_trans/oracle.py show <file.c>
"""
import contextlib
import math
import os
import re
import sys
from decimal import Decimal, localcontext, getcontext, Context, Overflow, \
    Inexact, InvalidOperation, ROUND_HALF_EVEN, ROUND_FLOOR, ROUND_CEILING, \
    ROUND_DOWN, ROUND_HALF_UP
from fractions import Fraction

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__))))))
TESTDIR = os.path.join(ROOT, "tests", "c", "p3", "dfp_trans")

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
try:
    from dfp_literal_oracle import PARAMS, parse_literal, ndig  # noqa: E402
except ImportError:  # literal oracle lives in scripts/p3 (other task's area)
    sys.path.insert(0, os.path.join(ROOT, "scripts", "p3"))
    from dfp_literal_oracle import PARAMS, parse_literal, ndig  # noqa: E402

# decimal tspec in trans_wid.c: {precision, emax, emin}
TS = {32: (7, 96, -95), 64: (16, 384, -383), 128: (34, 6144, -6143)}
BIAS = {32: 101, 64: 398, 128: 6176}
RM = {0: ROUND_HALF_EVEN, 1: ROUND_FLOOR, 2: ROUND_CEILING,
      3: ROUND_DOWN, 4: ROUND_HALF_UP}
PREC = 80  # working precision of the exact math cores

# Default-context operations (abs() on results, small arithmetic outside the
# hi() cores) must never truncate a _Decimal128 magnitude: keep the default
# precision well above the exact cores' working precision.
getcontext().prec = 2 * PREC


@contextlib.contextmanager
def hi(prec=PREC):
    with localcontext() as c:
        c.prec = prec
        yield c


def round_p(v, p, rm=0):
    """Round Decimal v to p significant digits in mode rm."""
    with localcontext() as c:
        c.prec = max(p, 1)
        c.rounding = RM[rm]
        return +v


def _atan_series(x, tol=None):
    """atan(x) for 0 <= x <= 1/4 via the Taylor series."""
    if tol is None:
        tol = Decimal(10) ** -(PREC + 10)
    s = +x
    t = +x
    x2 = x * x
    i = 0
    while True:
        i += 1
        t = -t * x2
        term = t / (2 * i + 1)
        if abs(term) < tol:
            break
        s += term
    return +s


def _d_atan(x):
    with hi(PREC + 20):
        if x < 0:
            return -_d_atan(-x)
        if x > 1:
            a = +_d_atan(1 / x)
            pi = 16 * _d_atan(Decimal(1) / 5) - 4 * _d_atan(Decimal(1) / 239)
            return +(pi / 2 - a)
        a = +x
        k = 0
        while a > Decimal("0.25"):
            a = a / (1 + (1 + a * a).sqrt())
            k += 1
        return +(_atan_series(a) * 2 ** k)


with hi(PREC + 20):
    PI = +(16 * _atan_series(Decimal(1) / 5) -
           4 * _atan_series(Decimal(1) / 239))
    LN2 = +Decimal(2).ln()
    LN10 = +Decimal(10).ln()

# Wide pi for reducing huge trigonometric arguments: the remainder
# x - 2*pi*n must stay exact even when x carries ~100 integer digits.
with hi(430):
    _PI_WIDE = +(16 * _atan_series(Decimal(1) / 5,
                                   Decimal(10) ** -424) -
                 4 * _atan_series(Decimal(1) / 239,
                                  Decimal(10) ** -424))


# ------------------------------------------------------------------ inputs --
# input value: (cls, sign, val); cls 0 zero, 1 finite, 2 inf, 3 nan
def parse_input(text, w):
    t = text.strip()
    neg = t.startswith("-")
    body = t[1:] if t[:1] in "+-" else t
    if body.lower() in ("inf", "infinity"):
        return (2, 1 if neg else 0, None), 0
    if body.lower().startswith("nan"):
        return (3, 0, None), 0
    sign, coeff, exp = parse_literal(t, w)
    p = TS[w][0]
    emax = TS[w][1]
    emin = TS[w][2]
    et = max(exp, len(str(coeff)) - 1 + exp - (p - 1))
    if et - exp > len(str(coeff)):
        return (0, sign, None), 34  # underflow -> zero
    q = coeff
    if et > exp:
        pk = 10 ** (et - exp)
        q, r = divmod(coeff, pk)
        if r:
            half = pk // 2
            if r > half or (r == half and q % 2 == 1):
                q += 1
                if q == 10 ** p:
                    q = 10 ** (p - 1)
                    et += 1
    etiny = emin - (p - 1)
    if et < etiny:
        # round to the minimum quantum (half-even), like dfp_round
        scale = 10 ** (etiny - et)
        qq, r = divmod(q, scale)
        if r:
            half = scale // 2
            if r > half or (r == half and qq % 2 == 1):
                qq += 1
        if qq == 0:
            return (0, sign, None), 34
        if qq == 10 ** p:
            qq = 10 ** (p - 1)
            etiny += 1
        q, et = qq, etiny
    if q == 0:
        return (0, sign, None), 0
    if len(str(q)) - 1 + et > emax:
        return (2, sign, None), 34  # overflow -> inf
    v = Decimal((sign, tuple(int(c) for c in str(q)), et))
    return (1, sign, v), 0


# ------------------------------------------------------------- result vals --
NANR = ("nan", 0, None, 0)


def EDOMR():
    return ("nan", 0, None, 33)


def POLE(s):
    return ("inf", s, None, 34)


def INFR(s):
    return ("inf", s, None, 0)


def ZERO(s):
    return ("zero", s, None, 0)


def ONE():
    return ("fin", 0, Decimal(1), 0)


def FIN(v):
    """v: signed Decimal result of an exact core."""
    if v == 0:
        return ("zero", 0, None, 0)
    return ("fin", 1 if v < 0 else 0, abs(v), 0)


def is_int(d):
    return d == d.to_integral_value(ROUND_HALF_EVEN)


# ------------------------------------------------------------------ cores --
def d_sin_cos(x):
    with hi():
        # Reduce x mod 2*pi at a precision scaled to the argument so the
        # remainder stays exact even for inputs with many integer digits.
        adj = x.adjusted() if x else 0
        with localcontext() as c:
            c.prec = max(PREC, adj + PREC + 40)
            tp = +(2 * _PI_WIDE)
            n = (x / tp).to_integral_value(rounding=ROUND_HALF_EVEN)
            r = x - tp * n
        r2 = r * r
        s = Decimal(0)
        c = Decimal(0)
        ts = r
        tc = Decimal(1)
        for k in range(1, 200):
            s += ts
            c += tc
            ts = -ts * r2 / ((2 * k) * (2 * k + 1))
            tc = -tc * r2 / ((2 * k) * (2 * k - 1))
            if abs(ts) < Decimal(10) ** -(PREC - 8) and \
               abs(tc) < Decimal(10) ** -(PREC - 8):
                break
        return +s, +c


def d_atan(x):
    return _d_atan(x)


def d_asin(x):
    with hi():
        if x < 0:
            return -d_asin(-x)
        if x == 1:
            return +PI / 2
        return +d_atan(x / (1 - x * x).sqrt())


def d_acos(x):
    with hi():
        return +(PI / 2 - d_asin(x))


def d_erf(x):
    with hi():
        if x < 0:
            return -d_erf(-x)
        if x > 5:
            return 1 - d_erfc(x)
        x2 = x * x
        t = +x
        s = +x
        for k in range(1, 500):
            t = -t * x2 / k
            term = t / (2 * k + 1)
            s += term
            if abs(term) < Decimal(10) ** -(PREC - 8):
                break
        return +s * 2 / PI.sqrt()


def d_erfc(x):
    with hi():
        if x < 0:
            return 2 - d_erfc(-x)
        if x <= 5:
            return 1 - d_erf(x)
        t = +x
        for k in range(300, 0, -1):
            t = x + (Decimal(k) / 2) / t
        return +((-x * x).exp() / PI.sqrt()) / t


def d_lgamma_pos(z):
    """ln Gamma(z), z > 0."""
    with hi():
        if z == 1 or z == 2:
            return Decimal(0)  # Gamma(1) = Gamma(2) = 1 exactly
        acc = Decimal(0)
        zz = +z
        while zz < 30:
            acc += zz.ln()
            zz += 1
        # Stirling asymptotic series for ln Gamma(zz), zz >= 30
        s = Decimal(0)
        Bs = _bernoullis(40)
        for k in range(1, 17):
            B = Bs[2 * k]
            s += Decimal(B.numerator) / Decimal(B.denominator) / \
            (2 * k * (2 * k - 1)) / zz ** (2 * k - 1)
        st = (zz - Decimal("0.5")) * zz.ln() - zz + \
            (2 * PI).ln() / 2 + +s
        return +(st - acc)


def _bernoullis(m):
    Bs = [Fraction(0)] * (m + 1)
    Bs[0] = Fraction(1)
    for n in range(1, m + 1):
        s = Fraction(0)
        for k in range(n):
            c = 1
            for i in range(k):
                c = c * (n + 1 - i) // (i + 1)
            s += c * Bs[k]
        Bs[n] = -s / (n + 1)
    return Bs


def lgamma_signed(v):
    """ln |Gamma(v)| for finite v != 0, v not a non-positive integer."""
    if v > 0:
        return d_lgamma_pos(v)
    with hi():
        n = int((-v).to_integral_value(rounding=ROUND_CEILING)) + 2
        prod = Decimal(1)
        zz = +v
        for _ in range(n):
            prod *= zz
            zz += 1
        return +(d_lgamma_pos(zz) - abs(prod).ln())


def tgamma_signed(v):
    if v > 0:
        with hi():
            try:
                return +d_lgamma_pos(v).exp()
            except Overflow:
                return Decimal((0, (1,), 7000))
    with hi():
        n = int((-v).to_integral_value(rounding=ROUND_CEILING)) + 2
        prod = Decimal(1)
        zz = +v
        for _ in range(n):
            prod *= zz
            zz += 1
        try:
            return +(d_lgamma_pos(zz).exp() / prod)
        except Overflow:
            return Decimal((0, (1,), 7000))


def sinpi_signed(x, xsign):
    """sin(pi*x) for finite nonzero x; returns signed Decimal."""
    f, s = _pi_reduce(abs(x))
    sg = (-1 if s else 1) * (-1 if xsign else 1)
    if f == Decimal("0.5"):
        return Decimal(sg)    # sin(pi*(n+1/2)) = +-1 exactly
    return sg * _sinpi_frac(f)


def _sinpi_frac(f):
    with hi():
        v, _ = d_sin_cos(PI * f)
        return +v


def cospi_signed(x, xsign):
    f, s = _pi_reduce(abs(x))
    cf = -1 if s else 1
    if f > Decimal("0.5"):
        f = 1 - f
        cf = -cf
    if f == Decimal("0.5"):
        return Decimal(0)
    with hi():
        _, c = d_sin_cos(PI * f)
        return +(Decimal(cf) * c)


def tanpi_signed(x, xsign):
    """Returns (value, pole); pole when x is a half-integer."""
    f = abs(x)
    n = int(f.to_integral_value(rounding=ROUND_FLOOR))
    f = f - n
    s = n & 1
    sf = (-1 if s else 1) * (-1 if xsign else 1)
    cf = -1 if s else 1
    if f > Decimal("0.5"):
        f = 1 - f
        cf = -cf
    if f == Decimal("0.5"):
        return Decimal(sf), True
    if f == Decimal("0.25"):
        return Decimal(sf * cf), False    # tan(pi/4) = 1 exactly
    with hi():
        v, c = d_sin_cos(PI * f)
        return +(Decimal(sf * cf) * v / c), False


def _pi_reduce(x):
    n = int(x.to_integral_value(rounding=ROUND_FLOOR))
    return x - n, n & 1


# ---------------------------------------------------------------- encoding --
# Expected values are generated with Python decimal's own rounding, not by
# mirroring the C encoder: the reference magnitude (computed independently
# at PREC digits) is rounded and quantized by a Context carrying the width's
# tspec (precision, Emin, Emax) and the test's rounding mode.  The context
# flags decide inexactness, overflow and underflow; the IEEE 754-2008 5.2
# quantum rule is applied afterwards: an inexact result (context Inexact
# flag, or an operation-inexact function whose result is never exact) takes
# the minimum-exponent cohort member -- exactly p digits in the normal
# range, the etiny quantum in the subnormal range -- while an exact result
# keeps its preferred exponent.


def _zero_exp(w, ideal):
    """Preferred exponent of an exact zero result, clamped to the
    encoding range (IEEE 754-2008 9.2 applyExponent)."""
    p, emax, emin = TS[w]
    return max(emin - (p - 1), min(emax - (p - 1), ideal))


def ideal_exp(fn, a, b, n, w):
    """Preferred exponent of an exact result (IEEE 754-2008 9.2):
    non-homogeneous functions (exp, log, trig, ...) prefer exponent 0;
    pow(x, y) prefers floor(y*Q(x)); rootn(x, n) prefers floor(Q(x)/n)
    rounded towards -infinity.  Zeros of pow(+-0, y) follow Python
    decimal (exponent 0)."""
    if a[0] != 1:
        return 0
    q = a[2].as_tuple().exponent
    if fn == "pow" or fn == "powr":
        if b is not None and b[0] == 1:
            return int((b[2] * q).to_integral_value(rounding=ROUND_FLOOR))
        return 0
    if fn == "pown" and n is not None:
        return n * q
    if fn == "rootn" and n is not None and n > 0:
        return q // n
    if fn == "cbrt":
        return q // 3
    if fn == "compoundn" and n is not None and n != 0:
        return n * (1 + a[2]).as_tuple().exponent
    return 0


def enc_fin(mag, sign, w, rm, opx=0, ideal=0):
    """Encode a finite magnitude >= 0: (kind, sign, digits, exp, errno),
    kind in {"fin", "inf", "zero"}."""
    p, emax, emin = TS[w]
    etiny = emin - (p - 1)
    if mag == 0:
        return "zero", sign, None, _zero_exp(w, ideal), 0
    # the engine rounds the SIGNED value (mpd_round: toward -inf rounds a
    # negative magnitude away from zero), so swap floor/ceiling here where
    # only the magnitude is rounded
    if sign and rm == 1:
        rm = 2
    elif sign and rm == 2:
        rm = 1
    c = Context(prec=p, Emin=emin, Emax=emax,
                rounding=RM[rm], clamp=0, traps=[])
    d = c.create_decimal(mag)
    if c.flags[Overflow]:
        return "inf", sign, None, None, 34
    t = d.as_tuple()
    digs = "".join(map(str, t.digits))
    e = t.exponent
    if digs.strip("0") == "":
        return "zero", sign, None, etiny, 34
    if not (c.flags[Inexact] or opx):
        # exact result: preferred exponent (IEEE 754-2008 9.2).  decimal
        # itself produces the cohort: adding an exact zero that carries
        # the ideal exponent makes add() express the sum at the ideal
        # exponent -- it appends the trailing zeros and, when the ideal
        # is unreachable (the coefficient would exceed p digits), rounds
        # to p digits at the closest reachable exponent (GDA
        # applyExponent).  clamp=0 keeps the exponent unclamped.
        cx = Context(prec=c.prec, Emin=c.Emin, Emax=c.Emax,
                     rounding=c.rounding, clamp=0, traps=[])
        d = cx.add(d, Decimal((0, (0,), ideal)))
        t = d.as_tuple()
        digs = "".join(map(str, t.digits))
        e = t.exponent
        return "fin", sign, digs, e, 0
    # inexact result: minimum-exponent cohort member (IEEE 754-2008 5.2)
    if d.adjusted() < emin:
        while e > etiny:	# subnormal: quantize down to etiny
            digs += "0"
            e -= 1
    else:
        while len(digs) < p:	# normal: keep exactly p digits
            digs += "0"
            e -= 1
    return "fin", sign, digs, e, 0


def finalize(res, w, rm, parse_en, opx=0, ideal=0):
    """res = (kind, sign, mag, en) -> (sign, cls, can, digits, nd, exp, err)."""
    kind, sign, mag, en = res
    en = en if en else parse_en
    if kind == "nan":
        return (0, 3, 1, "0", 1, 0, en)
    if kind == "inf":
        return (sign, 2, 1, "0", 1, 0, en)
    if kind == "zero":
        # exact zero: preferred exponent, clamped to the encoding range
        return (sign, 0, 1, "0", 1, _zero_exp(w, ideal), en)
    k, s, dig, e, en2 = enc_fin(mag, sign, w, rm, opx, ideal)
    if en2:
        en = en2
    if k == "inf":
        return (s, 2, 1, "0", 1, 0, en)
    if k == "zero":
        return (s, 0, 1, "0", 1, e, en)
    p, emax, emin = TS[w]
    # BID pack (dfp_pack32/64/128): while the exponent exceeds the encoding
    # field maximum, the encoder scales the coefficient up by appending
    # zeros (exact), so the decoded coefficient is the p-digit form.
    while len(dig) < p and e > emax - (p - 1):
        dig += "0"
        e -= 1
    return (s, 1, 1, dig, len(dig), e, en)



# --------------------------------------------------------------- dispatch --
# Every dispatcher returns (kind, sign, mag, errno), kind in
# {"nan","inf","zero","fin"}; results are built only from the head helpers
# NANR / EDOMR / POLE / INFR / ZERO / FIN below.


def FINS(sgn, mag):
    return ("fin", 1 if sgn else 0, abs(mag), 0)


def d_ln(x):
    with hi():
        return +x.ln()


def d_exp(x):
    with hi():
        return +x.exp()


def d_expm1(x):
    """exp(x) - 1 without cancellation (Taylor for |x| <= 1/2)."""
    with hi():
        if abs(x) > Decimal("0.5"):
            return +(x.exp() - 1)
        s = Decimal(0)
        t = Decimal(1)
        for n in range(1, 400):
            t = t * x / n
            s += t
            if abs(t) < Decimal(10) ** -(PREC + 10):
                break
        return +s


def d_pow(x, y):
    with hi():
        return +(x ** y)


def d_rootn(x, n):
    with hi():
        return +(x ** (Decimal(1) / Decimal(n)))


def _iroot(n, k):
    """Floor of the k-th root of the integer n >= 0 (Newton)."""
    if n < 2:
        return n
    x = 1 << (-(-n.bit_length() // k) + 1)
    while True:
        y = ((k - 1) * x + n // x ** (k - 1)) // k
        if y >= x:
            return x
        x = y


def _exact_root(v, k, prec):
    """If the positive Decimal v is exactly the k-th power of a decimal
    with at most prec digits, return that root, else None.  Mirrors the
    engine's rootn_snap: an exactly representable root is an exact
    result and keeps the preferred exponent (IEEE 754-2008 5.2)."""
    if k < 2 or prec * k > 2000:
        return None
    t = v.as_tuple()
    digs = list(t.digits)
    e = t.exponent
    while len(digs) > 1 and digs[-1] == 0:
        digs.pop()
        e += 1
    if e % k:
        return None
    n = int("".join(map(str, digs)))
    r = _iroot(n, k)
    if r ** k != n or len(str(r)) > prec:
        return None
    return Decimal((0, tuple(int(c) for c in str(r)), e // k))


def _sinh_series(x):
    s = Decimal(0)
    t = x
    x2 = x * x
    for n in range(1, 1200):
        s += t
        t = t * x2 / ((2 * n) * (2 * n + 1))
        if abs(t) < Decimal(10) ** -(PREC + 10):
            break
    return s


def _cosh_series(x):
    s = Decimal(1)
    t = Decimal(1)
    x2 = x * x
    for n in range(1, 400):
        t = t * x2 / ((2 * n - 1) * (2 * n))
        s += t
        if abs(t) < Decimal(10) ** -(PREC + 10):
            break
    return s


def _atanh_series(x):
    s = Decimal(0)
    t = x
    x2 = x * x
    for n in range(2000):
        s += t / (2 * n + 1)
        t = t * x2
        if abs(t) < Decimal(10) ** -(PREC + 10):
            break
    return s


def d_sinh(x):
    with hi():
        if abs(x) <= 1:
            return +_sinh_series(x)
        e = x.exp()
        return +((e - 1 / e) / 2)


def d_cosh(x):
    with hi():
        if abs(x) <= 1:
            return +_cosh_series(x)
        e = x.exp()
        return +((e + 1 / e) / 2)


def d_tanh(x):
    with hi():
        if abs(x) <= 1:
            return +(_sinh_series(x) / _cosh_series(x))
        e = x.exp()
        return +((e - 1 / e) / (e + 1 / e))


def d_asinh(x):
    with hi():
        if abs(x) <= Decimal("0.5"):
            return +2 * _atanh_series(x / ((x * x + 1).sqrt() + 1))
        return +(x + (x * x + 1).sqrt()).ln()


def d_acosh(x):
    with hi():
        return +(x + (x * x - 1).sqrt()).ln()


def d_atanh(x):
    with hi():
        if abs(x) <= Decimal("0.5"):
            return +_atanh_series(x)
        return +((1 + x).ln() - (1 - x).ln()) / 2


def d_ln1p(x):
    with hi():
        if abs(x) <= Decimal("0.5"):
            return +2 * _atanh_series(x / (2 + x))
        return +(1 + x).ln()


def op_inexact(fn, a, b, n):
    """True when the engine's general path blankets R->inex_op on the
    result: the operation is inexact even when the p-round happens to be
    exact, so the result must use the minimum-exponent cohort member
    (IEEE 754-2008 5.2).  Mirrors the engine's flag sites exactly:
    special cases (zeros, infinities, poles, exact integer powers)
    return before the blanket."""
    if fn in ("sin", "cos", "tan", "asin", "acos", "atan",
              "sinh", "cosh", "tanh", "asinh", "acosh", "atanh",
              "erf", "erfc"):
        return a[0] == 1
    if fn == "exp":
        return a[0] == 1   # exp(+-0) = 1 exactly (engine early-out)
    if fn == "expm1":
        return a[0] == 1
    if fn in ("exp2", "exp10", "exp2m1", "exp10m1"):
        return a[0] == 1 and not (is_int(a[2]) and abs(a[2]) <= 340)
    if fn == "log":
        return a[0] == 1 and a[2] != 1
    if fn in ("log1p", "logp1"):
        return a[0] == 1 and a[2] > -1
    if fn in ("pow", "powr"):
        return b is not None and b[0] == 1 and b[2] != 1 and \
            a[2] != 1 and \
            not (is_int(b[2]) and -65536 <= b[2] <= 65536)
    if fn == "atan2":
        return a[0] == 1 and b is not None and b[0] == 1
    return False



def odd_int(yc, yv):
    """dv_odd: finite integral odd value."""
    return yc == 1 and is_int(yv) and int(yv) % 2 != 0


# ---------------------------------------------------------------- families --
def trig_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2:
        return ("nan", 0, None, 33)
    if cls == 0:
        if fn in ("cos", "cospi"):
            return ("fin", 0, Decimal(1), 0)
        return ("zero", sgn, None, 0)
    if fn == "sin":
        return ("fin", 1 if d_sin_cos(v)[0] < 0 else 0,
                abs(d_sin_cos(v)[0]), 0)
    if fn == "cos":
        c = d_sin_cos(v)[1]
        return ("fin", 1 if c < 0 else 0, abs(c), 0)
    if fn == "tan":
        s, c = d_sin_cos(v)
        t = s / c
        return ("fin", 1 if t < 0 else 0, abs(t), 0)
    if fn == "sinpi":
        return ("fin", 1 if sinpi_signed(v, sgn) < 0 else 0,
                abs(sinpi_signed(v, sgn)), 0)
    if fn == "cospi":
        c = cospi_signed(v, sgn)
        return ("fin", 1 if c < 0 else 0, abs(c), 0)
    tv, pole = tanpi_signed(v, sgn)
    if pole:
        return ("inf", 1 if tv < 0 else 0, None, 34)
    return ("fin", 1 if tv < 0 else 0, abs(tv), 0)


def atan_res(a, w, divpi=False):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 0:
        return ("zero", sgn, None, 0)
    if cls == 2:
        if divpi:
            return ("fin", sgn, Decimal("0.5"), 0)
        return ("fin", sgn, PI / 2, 0)
    if divpi and abs(v) == 1:
        return ("fin", sgn, Decimal("0.25"), 0)   # atan(pi*+-1) = +-pi/4
    r = d_atan(v)
    if divpi:
        r = r / PI
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def inv_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2 or (cls == 1 and abs(v) > 1):
        return ("nan", 0, None, 33)
    if cls == 0:
        if fn in ("asin", "asinpi"):
            return ("zero", sgn, None, 0)
        if fn == "acospi":
            return ("fin", 0, Decimal("0.5"), 0)
        return ("fin", 0, PI / 2, 0)
    if fn == "asinpi" and abs(v) == 1:
        return ("fin", sgn, Decimal("0.5"), 0)
    if fn == "acospi" and v == -1:
        return ("fin", 0, Decimal(1), 0)
    r = d_asin(v) if fn in ("asin", "asinpi") else d_acos(v)
    if fn in ("asinpi", "acospi"):
        r = r / PI
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def _atan2_ref(ycls, ysgn, yv, xcls, xsgn, xv):
    """float pair for the independent double math.atan2 reference."""
    def f(cls, sgn, v):
        if cls == 0:
            return -0.0 if sgn else 0.0
        if cls == 2:
            return float("-inf") if sgn else float("inf")
        try:
            return float(v)
        except OverflowError:
            return None
    fy, fx = f(ycls, ysgn, yv), f(xcls, xsgn, xv)
    return None if fy is None or fx is None else (fy, fx)


def atan2_res(a, b, w, divpi):
    """C23 atan2(y, x): y = first C argument, x = second.

    The special-value branches follow C23 F.10.1.4; every non-NaN result
    is cross-checked against the independent double math.atan2 (libm)
    within double precision."""
    r = _atan2_res(a, b, w, divpi)
    if r[0] in ("fin", "zero"):
        fp = _atan2_ref(a[0], a[1], a[2], b[0], b[1], b[2])
        if fp is not None:
            ref = math.atan2(fp[0], fp[1])
            if divpi:
                ref /= math.pi
            val = float(r[2]) if r[2] is not None else 0.0
            if r[1]:
                val = -val
            if abs(val - ref) > 1e-6 * max(1.0, abs(ref)) + 1e-9:
                raise AssertionError(
                    "atan2 oracle disagrees with double math.atan2: "
                    f"y={a} x={b} oracle={val!r} ref={ref!r}")
    return r


def _atan2_res(a, b, w, divpi):
    ycls, ysgn, yv = a
    xcls, xsgn, xv = b
    if ycls == 3 or xcls == 3:
        return ("nan", 0, None, 0)
    if ycls == 0:
        # atan2(+-0, x): +-0 for x > 0 (incl +0, +inf), +-pi for x < 0
        if (xcls == 2 and not xsgn) or (xcls == 0 and not xsgn) or \
           (xcls == 1 and xv > 0):
            return ("zero", ysgn, None, 0)
        return ("fin", ysgn, Decimal(1) if divpi else PI, 0)
    if ycls == 2:
        if xcls == 2:
            t = (3 * PI) / 4 if xsgn else PI / 4
        else:
            t = PI / 2
        if ysgn:
            t = -t
        return ("fin", 1 if t < 0 else 0,
                abs(t) / PI if divpi else abs(t), 0)
    if xcls == 0:
        t = PI / 2
        if ysgn:
            t = -t
        return ("fin", 1 if t < 0 else 0,
                abs(t) / PI if divpi else abs(t), 0)
    if xcls == 2:
        if xsgn:
            return ("fin", ysgn, Decimal(1) if divpi else PI, 0)
        return ("zero", ysgn, None, 0)
    if divpi and (yv == xv or yv == -xv):
        # atan2pi(+-x, +-x): +-1/4 (x>0) or +-3/4 (x<0), sign follows y
        return ("fin", 1 if ysgn else 0,
                Decimal(1) / Decimal(4) if xv > 0 else Decimal(3) / Decimal(4),
                0)
    t = d_atan(yv / xv)
    if xv < 0:
        t = PI + t if yv > 0 else t - PI
    if divpi:
        t = t / PI
    return ("fin", 1 if t < 0 else 0, abs(t), 0)


def _exact_pow2(n):
    """2^n as an exact finite decimal (n may be negative)."""
    if n >= 0:
        return Decimal((0, tuple(map(int, str(2 ** n))), 0))
    return Decimal((0, tuple(map(int, str(5 ** -n))), n))


def _exact_pow10(n):
    """10^n as an exact finite decimal."""
    return Decimal((0, (1,), n))


def exp_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2:
        return ("zero", 0, None, 0) if sgn else ("inf", 0, None, 0)
    if cls == 0:
        return ("fin", 0, Decimal(1), 0)
    if fn == "exp2":
        if is_int(v) and abs(v) <= 340:
            return ("fin", 0, _exact_pow2(int(v)), 0)
        v = v * LN2
    elif fn == "exp10":
        if is_int(v) and abs(v) <= 340:
            return ("fin", 0, _exact_pow10(int(v)), 0)
        v = v * LN10
    r = d_exp(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def expm1_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if fn == "exp2m1":
        mul = LN2
    elif fn == "exp10m1":
        mul = LN10
    else:
        mul = None
    if cls == 2:
        if sgn:
            return ("fin", 1, Decimal(1), 0)
        return ("inf", 0, None, 0)
    if cls == 0:
        return ("zero", sgn, None, 0)
    if mul is not None:
        if is_int(v) and abs(v) <= 340:
            n = int(v)
            b = _exact_pow2(n) if fn == "exp2m1" else _exact_pow10(n)
            with hi(400):
                r = b - 1
            return ("fin", 1 if r < 0 else 0, abs(r), 0)
    v = v * mul if mul is not None else v
    r = d_expm1(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def _exact_log10(v):
    """log10(v) when v is an exact power of 10, else None."""
    t = v.as_tuple()
    d = list(t.digits)
    e = t.exponent
    while len(d) > 1 and d[-1] == 0:
        d.pop()
        e += 1
    return e if d == [1] else None


def _exact_log2(v):
    """log2(v) when v is an exact power of 2, else None."""
    t = v.as_tuple()
    d = list(t.digits)
    e = t.exponent
    while len(d) > 1 and d[-1] == 0:
        d.pop()
        e += 1
    n = int("".join(map(str, d)))
    if e > 0:
        return None                      # 2^k is never a multiple of 10
    if e == 0:
        return n.bit_length() - 1 if (n & (n - 1)) == 0 else None
    m = -e
    p = 5 ** m
    if n % p:
        return None
    q = n // p
    if q == 0 or (q & (q - 1)):
        return None
    return (q.bit_length() - 1) - m


def log_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 0:
        return ("inf", 1, None, 34)
    if v is None:
        return ("nan", 0, None, 33) if sgn else ("inf", 0, None, 0)
    if sgn:
        return ("nan", 0, None, 33)
    if fn == "log10":
        k = _exact_log10(v)
        if k is not None:
            return ("fin", 1 if k < 0 else 0, Decimal(k), 0)
    if fn == "log2":
        k = _exact_log2(v)
        if k is not None:
            return ("fin", 1 if k < 0 else 0, Decimal(k), 0)
    r = d_ln(v)
    if fn == "log2":
        r = r / LN2
    elif fn == "log10":
        r = r / LN10
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def log1p_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2:
        return ("nan", 0, None, 33) if sgn else ("inf", 0, None, 0)
    if cls == 0:
        return ("zero", sgn, None, 0)
    if cls == 1 and sgn:
        if v == -1:
            return ("inf", 1, None, 34)
        if v < -1:
            return ("nan", 0, None, 33)
    if fn in ("log10p1", "log2p1"):
        # 1+x computed exactly when its digit span is small (mirrors the
        # engine's span guard); an exact power of 10 / 2 gives an exact log.
        t = v + 1
        tu = t.as_tuple()
        span = (tu.exponent + len(tu.digits) - 1) - min(0, tu.exponent) + 1
        if span <= 48:
            with hi(64):
                u = v + 1
            k = _exact_log10(u) if fn == "log10p1" else _exact_log2(u)
            if k is not None:
                return ("fin", 1 if k < 0 else 0, Decimal(k), 0)
    r = d_ln1p(v)
    if fn == "log10p1":
        r = r / LN10
    elif fn == "log2p1":
        r = r / LN2
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def hyp_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if fn == "tanh":
        if cls == 2:
            return ("fin", sgn, Decimal(1), 0)
        if cls == 0:
            return ("zero", sgn, None, 0)
        r = d_tanh(v)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if cls == 2:
        if fn == "sinh":
            return ("inf", sgn, None, 0)
        return ("inf", 0, None, 0)
    if cls == 0:
        if fn == "cosh":
            return ("fin", 0, Decimal(1), 0)
        return ("zero", sgn, None, 0)
    if fn == "sinh":
        r = d_sinh(v)
    else:
        r = d_cosh(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def ahyp_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if fn == "asinh":
        if cls == 2:
            return ("inf", sgn, None, 0)
        if cls == 0:
            return ("zero", sgn, None, 0)
        r = d_asinh(v)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if fn == "acosh":
        if cls == 2:
            return ("nan", 0, None, 33) if sgn else ("inf", 0, None, 0)
        if cls == 0 or (cls == 1 and v < 1):
            return ("nan", 0, None, 33)
        if cls == 1 and v == 1:
            return ("zero", 0, None, 0)
        return ("fin", 0, d_acosh(v), 0)
    # atanh
    if cls == 2 or (cls == 1 and abs(v) > 1):
        return ("nan", 0, None, 33)
    if cls == 1 and abs(v) == 1:
        return ("inf", sgn, None, 34)
    if cls == 0:
        return ("zero", sgn, None, 0)
    r = d_atanh(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def erf_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if fn == "erf":
        if cls == 2:
            return ("fin", sgn, Decimal(1), 0)
        if cls == 0:
            return ("zero", sgn, None, 0)
        r = d_erf(v)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    # erfc
    if cls == 2:
        if sgn:
            return ("fin", 0, Decimal(2), 0)
        return ("zero", 0, None, 0)
    if cls == 0:
        return ("fin", 0, Decimal(1), 0)
    r = d_erfc(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def gamma_res(fn, a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    negint = cls == 1 and sgn and is_int(v)
    if fn == "lgamma":
        if cls == 2:	# lgamma(±inf): quiet infinity, no EDOM
            return ("inf", 0, None, 0)
        if cls in (0,) or negint:
            return ("inf", 0, None, 34)
        r = lgamma_signed(v)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if cls == 0:
        return ("inf", sgn, None, 34)
    if negint or (cls == 2 and sgn):
        return ("nan", 0, None, 33)
    if cls == 2:
        return ("inf", 0, None, 0)
    if cls == 1 and not sgn and is_int(v) and 1 <= int(v) <= 300:
        # engine: Gamma(n) = (n-1)! exactly for positive integer n <= 300
        f = 1
        for i in range(2, int(v)):
            f *= i
        return ("fin", 0, Decimal(f), 0)
    r = tgamma_signed(v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


def pow_res(fn, a, b, n, w):
    """pow / powr / pown / rootn / compoundn."""
    xc, xs, xv = a
    if fn in ("pow", "powr"):
        yc, ys, yv = b
    else:
        yc, ys, yv = 1, 0, None
    if fn == "pow":
        if yc == 0:
            return ("fin", 0, Decimal(1), 0)
        if xc == 1 and not xs and xv == 1:
            return ("fin", 0, Decimal(1), 0)  # pow(+1, y) == 1 even for NaN/inf
        if yc == 3 or xc == 3:
            return ("nan", 0, None, 0)
        if xc == 0:
            s = 1 if (xs and odd_int(yc, yv)) else 0
            return ("inf", s, None, 34) if ys else ("zero", s, None, 0)
        if xc == 2:
            s = 1 if (xs and odd_int(yc, yv)) else 0
            return ("zero", s, None, 0) if ys else ("inf", s, None, 0)
        if yc == 2:
            gt = abs(xv) > 1
            if gt != (ys == 1):
                return ("inf", 0, None, 0)
            return ("zero", 0, None, 0)
        if xs:
            if not is_int(yv):
                return ("nan", 0, None, 33)
            r = d_pow(-xv, yv)
            if odd_int(yc, yv):
                r = -r
            return ("fin", 1 if r < 0 else 0, abs(r), 0)
        r = d_pow(xv, yv)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if fn == "powr":
        if xc == 3 or yc == 3:
            return ("nan", 0, None, 0)
        if xc == 0:
            if yc == 0:
                return ("nan", 0, None, 0)
            if ys:
                return ("inf", 0, None, 34)
            return ("zero", 0, None, 0)
        if xc == 1 and not xs and xv == 1:
            if yc == 2:
                return ("nan", 0, None, 0)
            return ("fin", 0, Decimal(1), 0)
        if xs:
            return ("nan", 0, None, 33)
        if xc == 2:
            if yc == 0:
                return ("nan", 0, None, 0)
            if ys:
                return ("zero", 0, None, 0)
            return ("inf", 0, None, 0)
        if yc == 2:
            gt = xv > 1
            if gt != (ys == 1):
                return ("inf", 0, None, 0)
            return ("zero", 0, None, 0)
        r = d_pow(xv, yv)
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if fn == "pown":
        if n == 0:
            return ("fin", 0, Decimal(1), 0)
        if xc == 3:
            return ("nan", 0, None, 0)
        if xs and (n % 2):
            s = 1
        else:
            s = 0
        if xc == 0:
            return ("inf", s, None, 34) if n < 0 else ("zero", s, None, 0)
        if xc == 2:
            return ("inf", s, None, 0) if n > 0 else ("zero", s, None, 0)
        if xv == 1:
            return ("fin", s, Decimal(1), 0)
        r = d_pow(-xv if xs else xv, Decimal(n))
        if xs and (n % 2):
            r = -r
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    if fn == "rootn":
        if n == 0:
            return ("nan", 0, None, 33)
        if xc == 3:
            return ("nan", 0, None, 0)
        s = 1 if (xs and n % 2) else 0
        if xc == 0:
            return ("inf", s, None, 34) if n < 0 else ("zero", s, None, 0)
        if xc == 2:
            return ("inf", s, None, 0) if n > 0 else ("zero", s, None, 0)
        if xs and not n % 2:
            return ("nan", 0, None, 33)
        ex = _exact_root(abs(xv), n, TS[w][0]) if n > 0 else None
        if ex is not None:
            return ("fin", s, ex, 0)
        r = d_rootn(-xv if xs else xv, n)
        if xs:
            r = -r
        return ("fin", 1 if r < 0 else 0, abs(r), 0)
    # compoundn
    if xc == 2 and xs:	# x = -inf < -1: domain error for every n
        return ("nan", 0, None, 33)
    if n == 0:
        return ("fin", 0, Decimal(1), 0)
    if xc == 3:
        return ("nan", 0, None, 0)
    if xc == 0:
        return ("fin", 0, Decimal(1), 0)
    if xv == -1:
        return ("zero", 0, None, 0) if n > 0 else ("inf", 0, None, 34)
    if xc == 2:
        return ("inf", 0, None, 0) if n > 0 else ("zero", 0, None, 0)
    # (1+x) < 0 at width precision is the only domain error; x == -1 is
    # handled above as the n<0 pole (engine F_COMPOUNDN, trans_wid.c)
    one_x = None
    with hi():
        one_x = 1 + xv
    if one_x < 0:
        return ("nan", 0, None, 33)
    with hi():
        r = d_pow(one_x, Decimal(n))
    return ("fin", 0 if r >= 0 else 1, abs(r), 0)


def cbrt_res(a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2:
        return ("inf", sgn, None, 0)
    if cls == 0:
        return ("zero", sgn, None, 0)
    ex = _exact_root(abs(v), 3, TS[w][0])
    if ex is not None:
        return ("fin", 1 if sgn else 0, ex, 0)
    with hi():
        r = +(abs(v) ** (Decimal(1) / Decimal(3)))
    return ("fin", 1 if sgn else 0, r, 0)


def hypot_res(a, b, w):
    xc, xs, xv = a
    yc, ys, yv = b
    if xc == 2 or yc == 2:
        return ("inf", 0, None, 0)
    if xc == 3 or yc == 3:
        return ("nan", 0, None, 0)
    xv = xv if xc == 1 else Decimal(0)
    yv = yv if yc == 1 else Decimal(0)
    with hi():
        r = +((xv * xv + yv * yv).sqrt())
    return ("fin", 0, r, 0)
def rsqrt_res(a, w):
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 0:
        return ("inf", 0, None, 34)
    if sgn:
        return ("nan", 0, None, 33)
    if cls == 2:
        return ("zero", 0, None, 0)
    with hi():
        s = +v.sqrt()
    return FIN(1 / s)


def dispatch_res(fn, a, b, n, w):
    if fn in ("sin", "cos", "tan", "sinpi", "cospi", "tanpi"):
        return trig_res(fn, a, w)
    if fn in ("atan", "atanpi"):
        return atan_res(a, w, divpi=(fn == "atanpi"))
    if fn in ("asin", "asinpi", "acos", "acospi"):
        return inv_res(fn, a, w)
    if fn in ("atan2", "atan2pi"):
        return atan2_res(a, b, w, fn == "atan2pi")
    if fn in ("exp", "exp2", "exp10"):
        return exp_res(fn, a, w)
    if fn in ("expm1", "exp2m1", "exp10m1"):
        return expm1_res(fn, a, w)
    if fn in ("log", "log2", "log10"):
        return log_res(fn, a, w)
    if fn in ("log1p", "logp1", "log10p1", "log2p1"):
        return log1p_res(fn, a, w)
    if fn in ("sinh", "cosh", "tanh"):
        return hyp_res(fn, a, w)
    if fn in ("asinh", "acosh", "atanh"):
        return ahyp_res(fn, a, w)
    if fn in ("erf", "erfc"):
        return erf_res(fn, a, w)
    if fn in ("tgamma", "lgamma"):
        return gamma_res(fn, a, w)
    if fn in ("pow", "powr", "pown", "rootn", "compoundn"):
        return pow_res(fn, a, b, n, w)
    if fn == "cbrt":
        return cbrt_res(a, w)
    if fn == "rsqrt":
        return rsqrt_res(a, w)
    if fn == "hypot":
        return hypot_res(a, b, w)
    raise ValueError("unknown fn %r" % fn)


# ------------------------------------------------------------- test parser --
STR = r'"((?:[^"\\]|\\.)*)"'


def parse_arrays(src):
    arrs = {}
    for m in re.finditer(
            r'static const char \*const (\w+)\[\]\[2\] = \{(.*?)\n\};',
            src, re.S):
        arrs[m.group(1)] = [tuple(re.findall(STR, pm.group(1)))
                            for pm in re.finditer(r'\{([^{}]*)\}', m.group(2))]
    for m in re.finditer(r'static const char \*const (\w+)\[\] = \{(.*?)\n\};',
                         src, re.S):
        arrs[m.group(1)] = re.findall(STR, m.group(2))
    m = re.search(r'static const struct \{\s*const char \*fn;\s*'
                  r'const char \*in;\s*\} (\w+)\[\] = \{(.*?)\n\};', src, re.S)
    if m:
        arrs[m.group(1)] = [tuple(re.findall(STR, pm.group(1)))
                            for pm in re.finditer(r'\{([^{}]*)\}', m.group(2))]
    return arrs


def case_order(src, arrs):
    body = src[src.index("int main"):]
    out = []
    if "for (unsigned m = 0" in body:
        for md in range(5):
            out.append(("mode", md))
            for fn, inp in arrs["cases"]:
                kind = 2 if fn == "pow" else 1
                for wd in (32, 64, 128):
                    out.append((fn, wd, inp, kind))
        return out
    for lm in re.finditer(
            r'for \(unsigned i = 0; i < sizeof (\w+) / sizeof \1\[0\]; i\+\+\)'
            r' \{(.*?)\n\t\}', body, re.S):
        entries = arrs[lm.group(1)]
        cms = list(re.finditer(r'CASE(\w+)_(32|64|128)\(\s*(\w+)\s*,',
                               lm.group(2)))
        for e in entries:
            inp = "|".join(e) if isinstance(e, tuple) else e
            for cm in cms:
                kind = {"1": 1, "2": 2, "N": 3}[cm.group(1)]
                fn = cm.group(3)
                out.append((fn, int(cm.group(2)), inp, kind))
    return out


def expected_lines(path):
    with open(path) as fh:
        src = fh.read()
    src = re.sub(r'//[^\n]*', '', src)
    arrs = parse_arrays(src)
    order = case_order(src, arrs)
    lines = []
    rm = 0
    for item in order:
        if item[0] == "mode":
            rm = item[1]
            lines.append("mode %d 0" % rm)
            continue
        fn, wd, inp, kind = item
        lines.append(eval_case(fn, wd, inp, kind, rm))
    return lines


def c_atoll(s):
    m = re.match(r'\s*([+-]?\d+)', s)
    return int(m.group(1)) if m else 0


def eval_case(fn, wd, inp, kind, rm):
    if kind == 2:
        f1, f2 = inp.split("|", 1)
        a, ea = parse_input(f1, wd)
        b, eb = parse_input(f2, wd)
        n = None
        pe = ea or eb
    elif kind == 3:
        f1, f2 = inp.split("|", 1)
        a, pe = parse_input(f1, wd)
        b = None
        n = c_atoll(f2)
    else:
        a, pe = parse_input(inp, wd)
        b, n = None, None
    res = dispatch_res(fn, a, b, n, wd)
    f = finalize(res, wd, rm, pe,
                 op_inexact(fn, a, b, n),
                 ideal_exp(fn, a, b, n, wd))
    return "%s %d %s %d %d %d %s %d %d %d" % ((fn, wd, inp) + f)


def main(argv):
    if len(argv) >= 2 and argv[1] == "gen-expected":
        files = argv[2:] or sorted(f for f in os.listdir(TESTDIR)
                                   if f.endswith(".c"))
        for f in files:
            path = f if os.path.isabs(f) else os.path.join(TESTDIR, f)
            exp = expected_lines(path)
            with open(path[:-2] + ".expected", "w") as fh:
                fh.write("\n".join(exp) + "\n")
        print("wrote %d expected files" % len(files))
        return 0
    if len(argv) == 3 and argv[1] == "show":
        path = argv[2] if os.path.isabs(argv[2]) else \
            os.path.join(TESTDIR, argv[2])
        print("\n".join(expected_lines(path)))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
