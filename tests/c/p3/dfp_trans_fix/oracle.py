#!/usr/bin/env python3
"""Oracle for the dfp_trans_fix suite (ELEC-762, PH3-DFPFIX).

Imports the base oracle (tests/c/p3/dfp_trans/oracle.py) and:

1. patches the transcendental cores for the huge-argument sentinels the
   engine uses (mpd_exp's overflow guard returns 1e+/-1000000 beyond
   |x| >= 1e18*ln2, far beyond every width's encoding range, so the
   sentinel and the true value encode identically);
2. re-implements the result encoding as a transliteration of the engine's
   enc_fin (libc/src/dfp/trans/trans_core.c / trans_wid.c), including
   directed-rounding overflow/underflow delivery and the fenv flag word
   (the base suite does not check flags; this one prints fetestexcept as
   the 11th field).

Line format: fn width input sign cls canonical digits ndigits exp errno
flags(hex).
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
BASE_DIR = os.path.dirname(HERE) + "/dfp_trans"
sys.path.insert(0, BASE_DIR)
import oracle as base  # noqa: E402
from decimal import Decimal, ROUND_HALF_EVEN  # noqa: E402

TESTDIR = HERE

BIG = Decimal(15000)                 # e^+-15000 is beyond every width
HUGE = Decimal((0, (1,), 999000))    # beyond every width's Emax (6144),
TINY = Decimal((0, (1,), -999000))   # ...and underflow sentinel; kept
                                     # inside Python's Emax/Emin so that
                                     # context ops on it don't trap


# ---------------------------------------------------- patched math cores --
def _odd_int(y):
    return y == y.to_integral_value(ROUND_HALF_EVEN) and int(y) % 2 != 0


_orig = {name: getattr(base, name) for name in
         ("d_exp", "d_expm1", "d_pow", "d_sinh", "d_cosh", "d_tanh")}


def d_exp2(x):
    if x >= BIG:
        return HUGE
    if x <= -BIG:
        return TINY
    return _orig["d_exp"](x)


def d_expm12(x):
    if x >= BIG:
        return HUGE
    if x <= -BIG:
        return Decimal(-1)
    return _orig["d_expm1"](x)


def d_pow2(x, y):
    ax = -x if x < 0 else x
    if ax != 1:
        with base.hi():
            t = y * base.d_ln(ax)
        if t >= BIG:
            neg = x < 0 and _odd_int(y)
            return -HUGE if neg else HUGE
        if t <= -BIG:
            neg = x < 0 and _odd_int(y)
            return -TINY if neg else TINY
    return _orig["d_pow"](x, y)


def d_sinh2(x):
    if x >= BIG:
        return HUGE
    if x <= -BIG:
        return -HUGE
    return _orig["d_sinh"](x)


def d_cosh2(x):
    if x <= -BIG or x >= BIG:
        return HUGE
    return _orig["d_cosh"](x)


def d_tanh2(x):
    if x >= 300:
        return Decimal(1)
    if x <= -300:
        return Decimal(-1)
    return _orig["d_tanh"](x)


base.d_exp = d_exp2
base.d_expm1 = d_expm12
base.d_pow = d_pow2
base.d_sinh = d_sinh2
base.d_cosh = d_cosh2
base.d_tanh = d_tanh2


def pown_res(a, n, w):
    """pown with the engine's sign handling (trans_wid.c F_POWN): the
    magnitude is pow(|x|, n) and the sign is xs && n odd.  The base
    oracle double-negates the odd case."""
    xv = a[2]
    xs, xc = a[1], a[0]
    if n == 0:
        return ("fin", 0, Decimal(1), 0)
    if xc == 3:
        return ("nan", 0, None, 0)
    s = 1 if (xs and n % 2) else 0
    if xc == 0:
        return ("inf", s, None, 34) if n < 0 else ("zero", s, None, 0)
    if xc == 2:
        return ("inf", s, None, 0) if n > 0 else ("zero", s, None, 0)
    res = base.dispatch_res("pown", (xc, 0, xv), None, n, w)
    return (res[0], s, res[2], res[3])


def expm1_res2(fn, a, w):
    """base.expm1_res with the integer early-out's abs() INSIDE the
    hi(400) block: Python abs() rounds to the ambient context, so
    taking it outside pre-rounds the exact b^n - 1 to PREC digits and
    hides the operation's inexactness from the encoder."""
    cls, sgn, v = a
    if cls == 3:
        return ("nan", 0, None, 0)
    if cls == 2:
        if sgn:
            return ("fin", 1, Decimal(1), 0)
        return ("inf", 0, None, 0)
    if cls == 0:
        return ("zero", sgn, None, 0)
    mul = base.LN2 if fn == "exp2m1" else \
        (base.LN10 if fn == "exp10m1" else None)
    if mul is not None and base.is_int(v) and abs(v) <= 340:
        n = int(v)
        b = base._exact_pow2(n) if fn == "exp2m1" else base._exact_pow10(n)
        with base.hi(400):
            r = b - 1
            mag = abs(r)
        return ("fin", 1 if r < 0 else 0, mag, 0)
    r = base.d_expm1(v * mul if mul is not None else v)
    return ("fin", 1 if r < 0 else 0, abs(r), 0)


base.expm1_res = expm1_res2


# ------------------------------------------------ huge-argument trig reduc --
# The base oracle reduces x mod 2*pi with _PI_WIDE (~430 digits), exact
# only for arguments with up to ~300 integer digits.  For the D128
# sentinels (9.99e6143 ...) mirror the engine's Payne-Hanek long
# division (trans_core.c trig_reduce_big): with S large enough,
# P = floor(2*pi*10^S) is an exact integer and
# (X*10^S mod P) / 10^S = x mod 2*pi carries ~60 good fractional
# digits, because the truncation of P contributes M*(2*pi*10^S - P)
# with M = floor(x / 2*pi) < 10^L and 10^S > 10^(L+60).
_TBL_SRC = os.path.join(HERE, "../../../../libc/src/dfp/trans/trans_core.c")


def _twopi_table():
    with open(_TBL_SRC) as fh:
        m = re.search(r"twopi_digits\[\]\s*=(.*?);", fh.read(), re.S)
    return "".join(re.findall(r'"([^"]*)"', m.group(1)))


_TBL = _twopi_table()
sys.set_int_max_str_digits(100000)

_base_sin_cos = base.d_sin_cos


def d_sin_cos_big(x):
    if x < 0:
        s, c = d_sin_cos_big(-x)
        return (-s, c)
    if x.adjusted() <= 150:
        return _base_sin_cos(x)
    t = x.as_tuple()
    nd, E = len(t.digits), t.exponent
    L = nd + E                       # decimal digits of the integer x
    S = max(0, -E) + L + 62          # scale: x*10^S is an integer
    if S + 1 > len(_TBL):
        return _base_sin_cos(x)      # beyond the table; base path
    digs = int("".join(map(str, t.digits)))
    P = int(_TBL[:S + 1])            # floor(2*pi*10^S)
    R = digs * 10 ** (E + S) % P if E + S > 0 else digs % P
    with base.hi(140):
        rho = Decimal(R) / Decimal(10) ** S
    return _base_sin_cos(rho)


base.d_sin_cos = d_sin_cos_big


# cospi of a tiny x: the engine's mpd_cospi computes 1 - (pi*f)^2/2 at
# precision scaled to delta, so the p-round of 1.000...0 is inexact.
# The base oracle computes cos at PREC digits, where the deviation from
# 1 vanishes -- mirror the engine by placing the deviation at delta's
# exact digit position (the encoding only needs the magnitude to fall
# in the 1.000...0 rounding bucket).
_base_trig_res = base.trig_res


def trig_res2(fn, a, w):
    if fn != "cospi" or a[0] != 1:
        return _base_trig_res(fn, a, w)
    x = a[2]
    f, s = base._pi_reduce(abs(x))
    cf = -1 if s else 1
    if f > Decimal("0.5"):
        f = 1 - f
        cf = -cf
    if f == Decimal("0.5"):
        return ("fin", 0, Decimal(0), 0)
    with base.hi(120):
        d2 = (base.PI * f) ** 2 / 2
    if d2 > 0 and d2.adjusted() < -(base.TS[w][0] + 2):
        e2 = d2.adjusted()
        with base.hi(160 - e2):
            mag = +(Decimal(cf) *
                   (Decimal(1) - Decimal((0, (1,), e2))))
        return ("fin", 1 if mag < 0 else 0, mag.copy_abs(), 0)
    with base.hi():
        mag = +(Decimal(cf) * base.d_sin_cos(base.PI * f)[1])
    return ("fin", 1 if mag < 0 else 0, mag.copy_abs(), 0)


base.trig_res = trig_res2


# hypot: the engine computes the smaller/larger square ratio at
# precision scaled to the exponent gap (or returns |b| with inex_op
# beyond the coefficient budget), so the result is inexact whenever
# the true hypot is not exactly representable -- computing the square
# sum at wide precision reproduces the deviation and its p-round.
_hypot_opx = [False]


def hypot_res2(a, b, w):
    """Mirror of the engine's F_HYPOT (trans_wid.c): squares are formed
    at wp; when the smaller square sits more than wp decades below the
    larger, the ratio path runs at precision e2 = p + gap + 16, or
    beyond the coefficient budget (e2 > cap) the result is an op-
    inexact |b|; otherwise the sum at wp and the sqrt at p."""
    p = base.TS[w][0]
    wp = p + 12
    cap = 2066			# MPD_CAP - MPD_GUARD - 2
    _hypot_opx[0] = False
    ac, asg, av = a
    bc, bsg, bv = b
    if ac == 2 or bc == 2:
        return ("inf", 0, None, 0)
    if ac == 3 or bc == 3:
        return ("nan", 0, None, 0)
    av = av if ac == 1 else Decimal(0)
    bv = bv if bc == 1 else Decimal(0)
    with base.hi(wp):
        xs = av * av
        ys = bv * bv
    if av > bv:
        bb, ts, us = av, ys, xs
    else:
        bb, ts, us = bv, xs, ys
    if ts != 0 and us != 0 and ts.adjusted() < us.adjusted() - wp:
        e2 = p + (us.adjusted() - ts.adjusted()) + 16
        if e2 > cap:
            _hypot_opx[0] = True
            return ("fin", 0, bb, 0)
        with base.hi(e2):
            q = ts / us
            s2 = 1 + q
            q2 = s2.sqrt()
            r = bb * q2
        return ("fin", 0, r, 0)
    with base.hi(wp):
        s = xs + ys
    with base.hi(p + 12):	# above p: the enc p-round flags INEXACT
        r = s.sqrt()		# exactly when the engine's mpd_sqrt does
    return r and ("fin", 0, r, 0) or ("zero", 0, None, 0)


base.hypot_res = hypot_res2


def dispatch_res(fn, a, b, n, w):
    if fn == "powr" and b is not None and b[0] == 0:
        # powr(x, +-0): NaN for x = 0, inf or NaN; exact 1 otherwise
        # (trans_wid.c F_POWR)
        if a[0] in (0, 2, 3):
            return ("nan", 0, None, 0)
        return ("fin", 0, Decimal(1), 0)
    if fn == "pown":
        return pown_res(a, n, w)
    if fn == "pow" and a[0] == 1 and a[2] == -1 and b is not None and \
            b[0] == 1 and base.is_int(b[2]):
        # pow(-1, integer): the engine's general path computes
        # exp(y*ln 1) = 1 exactly (ln of 1 is an exact 0 in the mpd
        # core), sign from the odd/even exponent -- no blanket
        # operation-inexact, no preferred-exponent cohort padding
        # (trans_wid.c F_POW, probe-verified)
        return ("fin", int(b[2]) % 2, Decimal(1), 0)
    if fn == "compoundn":
        return compoundn_res(a, n, w)
    return base.dispatch_res(fn, a, b, n, w)


def _reduce(d):
    """Strip trailing zeros of a finite Decimal's coefficient (the
    engine's mpd_norm runs after every addsub/mul, so 1+9 comes out as
    1E+1, not 10)."""
    if d == 0:
        return d
    t = d.as_tuple()
    digs = list(t.digits)
    exp = t.exponent
    while len(digs) > 1 and digs[-1] == 0:
        digs.pop()
        exp += 1
    return Decimal((t.sign, tuple(digs), exp))


def compoundn_res(a, n, w):
    """compoundn with the engine's F_COMPOUNDN special-case order: the
    domain check is (1 + x) < 0 at width precision, not x < -1, so
    x = -0.1 or -0.999 is a valid base; x == -1 is the n<0 pole.  The
    base and the pown result come out reduced (mpd_norm), and the
    preferred exponent is t.exp * n of the reduced base."""
    xc, xa, xv = a
    if xc == 2 and xa:
        return ("nan", 0, None, 33)	# x = -inf < -1: domain error, any n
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
    with base.hi():
        t = 1 + xv
    if t < 0:
        return ("nan", 0, None, 33)
    t = _reduce(t)
    if t == 0:
        return ("zero", 0, None, 0)
    with base.hi():
        r = t ** int(n)
    r = _reduce(r)
    return ("fin", 0, r.copy_abs(), 0)


# ------------------------------------------- engine flag / ideal mirrors --
_orig_op_inexact = base.op_inexact
_orig_ideal_exp = base.ideal_exp
_orig_erf_res = base.erf_res
_orig_gamma_res = base.gamma_res


def op_inexact2(fn, a, b, n):
    if fn == "pow" and a[0] == 1 and a[2] == -1 and b is not None and \
            b[0] == 1 and base.is_int(b[2]):
        return False		# pow(-1, integer) is exact (dispatch_res)
    if fn == "hypot":
        return _hypot_opx[0]	# only the coefficient-budget path
    return _orig_op_inexact(fn, a, b, n)


def ideal_exp2(fn, a, b, n, w):
    if fn == "compoundn" and n is not None and n != 0 and a[0] == 1:
        with base.hi(base.TS[w][0] + 12):
            t = 1 + a[2]
        if t == 0:
            return 0
        return n * _reduce(t).as_tuple().exponent
    return _orig_ideal_exp(fn, a, b, n, w)


def erf_res2(fn, a, w):
    if fn == "erfc" and a[0] == 1 and a[2] > 0 and base.d_erfc(a[2]) == 0:
        # the wide core's exp underflowed to 0 -- the engine's exp hits
        # its underflow sentinel too, and the enc underflow branch makes
        # the zero; feed enc_round a 1E-true-exp magnitude
        with base.hi(80):
            e = (-a[2] * a[2] - (a[2] * base.PI.sqrt()).ln()) / \
                Decimal(10).ln()
        return ("fin", 0, Decimal((0, (1,), max(int(e), -999999))), 34)
    return _orig_erf_res(fn, a, w)


def gamma_res2(fn, a, w):
    if fn == "lgamma" and a[0] == 2:
        return ("inf", 0, None, 0)	# lgamma(inf) is a quiet infinity
    return _orig_gamma_res(fn, a, w)


base.op_inexact = op_inexact2
base.ideal_exp = ideal_exp2
base.erf_res = erf_res2
base.gamma_res = gamma_res2


# -------------------------------------------- engine result encoding mirror --
FE_INVALID, FE_DIVBYZERO, FE_OVERFLOW, FE_UNDERFLOW, FE_INEXACT = \
    0x1, 0x4, 0x8, 0x10, 0x20


def _mpd_round(coeff, e, sign, prec, rm):
    """Mirror of engine mpd_round (trans_mpd.c): value = coeff * 10**e
    (coeff > 0), rounded to prec significant digits with mode rm applied
    to the SIGNED value.  Returns (digits, exp, inex)."""
    while coeff % 10 == 0:
        coeff //= 10
        e += 1
    s = str(coeff)
    n = len(s)
    if n <= prec:
        return s, e, 0
    de = e + n - prec
    keep = s[:prec]
    d5 = int(s[prec])
    rest = any(c != "0" for c in s[prec + 1:])
    if rm == 1:			# toward -inf
        up = sign
    elif rm == 2:		# toward +inf
        up = not sign
    elif rm == 3:		# toward zero
        up = 0
    elif rm == 4:		# ties away from zero
        up = d5 >= 5
    else:			# 0: half-even
        up = d5 > 5 or (d5 == 5 and (rest or (int(keep[-1]) & 1)))
    if up:
        v = int(keep) + 1
        if v == 10 ** prec:
            v = 10 ** (prec - 1)
            de += 1
        keep = str(v)
    return keep, de, 1


def enc_round(mag, sign, w, rm, opx, ideal):
    """enc_fin transliteration.  Returns (kind, sign, digs, e, errno,
    flags); kind in {"fin", "inf", "zero"}."""
    p, emax, emin = base.TS[w]
    etiny = emin - (p - 1)
    if mag == 0:
        return "zero", sign, "0", base._zero_exp(w, ideal), 0, 0
    t = mag.as_tuple()
    coeff = int("".join(map(str, t.digits)))
    digs, e, inex = _mpd_round(coeff, t.exponent, sign, p, rm)
    k = len(digs)
    flags = 0
    if inex or opx:
        flags |= FE_INEXACT
    if opx and k < p:		# operation-inexact: full-precision cohort
        digs += "0" * (p - k)
        e -= p - k
        k = p
        inex = 1
    if not opx and not inex:	# exact: pad toward the preferred exponent
        while e > ideal and k < p:
            digs += "0"
            k += 1
            e -= 1
    if e + k - 1 > emax:	# overflow
        flags |= FE_OVERFLOW | FE_INEXACT
        if rm == 0 or rm == 4 or (rm == 1 and sign) or (rm == 2 and not sign):
            return "inf", sign, None, None, 34, flags
        return "fin", sign, "9" * p, emax - p + 1, 34, flags
    if e + k - 1 < emin:	# underflow: round to the subnormal quantum
        tkeep = e - etiny + k
        if tkeep < 1:
            tkeep = 1
        digs, e, inex2 = _mpd_round(int(digs), e, sign, tkeep, rm)
        k = len(digs)
        if inex2:
            flags |= FE_INEXACT
        if e <= etiny - 2 or (e == etiny - 1 and not (
                digs[0] >= "6" or (digs[0] == "5" and (
                    (rm == 2 and not sign) or (rm == 1 and sign) or rm == 4)))):
            return "zero", sign, "0", etiny, 34, flags | FE_UNDERFLOW | FE_INEXACT
        if e == etiny - 1:	# up-round to the smallest quantum
            return "fin", sign, "1", etiny, 0, flags | FE_UNDERFLOW | FE_INEXACT
        # kept subnormal: the engine raises UNDERFLOW only when the
        # result was inexact (inex / inex2 / inex_op)
        if inex or inex2 or opx:
            while e > etiny:
                digs += "0"
                k += 1
                e -= 1
            flags |= FE_UNDERFLOW
    return "fin", sign, digs, e, 0, flags


def conv_flags(text, w):
    """Flags raised by converting the literal to the width (the test
    macros clear the flags only before the conversion): overflow,
    underflow, or an inexact p-digit round of an exactly-valued
    literal."""
    a, en = base.parse_input(text, w)
    if en:
        return 0x28 if a[0] == 2 else 0x30	# overflow / underflow
    if a[0] == 1 and a[2] != Decimal(text):
        return 0x20
    return 0


def finalize(res, w, rm, parse_en, opx, ideal):
    kind, sign, mag, en = res
    en = en if en else parse_en
    if kind == "nan":
        return (0, 3, 1, "0", 1, 0, en, FE_INVALID if en == 33 else 0)
    if kind == "inf":
        # a pole (res errno already set, e.g. rootn of a zero) raises
        # DIVBYZERO; a quiet infinity carries no flags of its own
        fl = FE_DIVBYZERO if res[3] == 34 else 0
        return (sign, 2, 1, "0", 1, 0, en, fl)
    if kind == "zero":
        return (sign, 0, 1, "0", 1, base._zero_exp(w, ideal), en, 0)
    kind2, sgn, digs, e, en2, flags = enc_round(mag, sign, w, rm, opx, ideal)
    if en2:
        en = en2
    if kind2 == "inf":
        return (sgn, 2, 1, "0", 1, 0, en, flags)
    if kind2 == "zero":
        return (sgn, 0, 1, "0", 1, e, en, flags)
    p, emax, emin = base.TS[w]
    while len(digs) < p and e > emax - (p - 1):
        digs += "0"		# BID pack: encoder scales up exact results
        e -= 1
    return (sgn, 1, 1, digs, len(digs), e, en, flags)


def eval_line(fn, wd, inp, kind, rm):
    if kind == 2:
        f1, f2 = inp.split("|", 1)
        a, ea = base.parse_input(f1, wd)
        b, eb = base.parse_input(f2, wd)
        n = None
        pe = ea or eb
        cf = conv_flags(f1, wd) | conv_flags(f2, wd)
    elif kind == 3:
        f1, f2 = inp.split("|", 1)
        a, pe = base.parse_input(f1, wd)
        b = None
        n = base.c_atoll(f2)
        cf = conv_flags(f1, wd)
    else:
        a, pe = base.parse_input(inp, wd)
        b, n = None, None
        cf = conv_flags(inp, wd)
    res = dispatch_res(fn, a, b, n, wd)
    f = finalize(res, wd, rm, pe,
                 base.op_inexact(fn, a, b, n),
                 base.ideal_exp(fn, a, b, n, wd))
    f = f[:7] + (f[7] | cf,)
    return "%s %d %s %d %d %d %s %d %d %d %x" % ((fn, wd, inp) + f)


def expected_lines(path):
    with open(path) as fh:
        src = fh.read()
    src = re.sub(r"//[^\n]*", "", src)
    arrs = base.parse_arrays(src)
    order = base.case_order(src, arrs)
    lines = []
    rm = 0
    for item in order:
        if item[0] == "mode":
            rm = item[1]
            lines.append("mode %d 0" % item[1])
        else:
            fn, wd, inp, kind = item
            lines.append(eval_line(fn, wd, inp, kind, rm))
    return lines


def check_base():
    """Regenerate the base suite's expectations with this oracle (flags
    stripped) and diff against the shipped .expected files."""
    bad = 0
    for f in sorted(os.listdir(base.TESTDIR)):
        if not f.endswith(".c"):
            continue
        path = os.path.join(base.TESTDIR, f)
        mine = [" ".join(l.split()[:10]) for l in expected_lines(path)]
        with open(path[:-2] + ".expected") as fh:
            theirs = fh.read().splitlines()
        if mine != theirs:
            bad += 1
            print("MISMATCH", f)
            for i, (m, t) in enumerate(zip(mine, theirs)):
                if m != t:
                    print("  line %d:\n    mine %r\n    base %r" % (i, m, t))
                    break
    print("check-base:", "OK" if not bad else "%d files differ" % bad)
    return bad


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
    if len(argv) == 2 and argv[1] == "check-base":
        return 1 if check_base() else 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
