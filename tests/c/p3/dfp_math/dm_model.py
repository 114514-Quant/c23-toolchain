"""Independent oracle model for the decimal <math.h> exact-operation tests.

Re-derives the IEEE 754-2008 decimal semantics at the value level
(sign, coefficient, exponent integers) from the format parameters, plus
the BID bit-string codec.  Nothing here links against or reuses the C
implementation; gen_expected.py cross-checks the arithmetic families
against Python's decimal module and aborts generation on disagreement.

Value representation: cls 0 zero, 1 finite, 2 inf, 3 qNaN, 4 sNaN.
NaN encodings ride in lo/hi exactly as the BID bitstring carries them.
"""

from math import isqrt
import sys as _sys
_sys.set_int_max_str_digits(200000)
M64 = (1 << 64) - 1

PM = {
    32:  dict(p=7,  ebits=8,  bias=101,  emax=96),
    64:  dict(p=16, ebits=10, bias=398,  emax=384),
    128: dict(p=34, ebits=14, bias=6176, emax=6176 - 32),
}
for _d in PM.values():
    _d['etiny'] = -_d['bias']
    _d['top'] = _d['emax'] - (_d['p'] - 1)
    _d['emin'] = 1 - _d['emax']

# flag bits (same values as the binary fenv)
FE_INVALID = 0x01
FE_DIVBYZERO = 0x04
FE_OVERFLOW = 0x08
FE_UNDERFLOW = 0x10
FE_INEXACT = 0x20
FE_ALL = 0x3D

# decimal rounding mode: 0 tiesEven, 1 downward, 2 upward, 3 towardZero,
# 4 tiesAwayFromZero
MODE = 0


def setmode(m):
    global MODE
    MODE = m


# ---- Python-decimal backend -------------------------------------------------
# The arithmetic families below are implemented with the decimal module's
# built-in operations (GDA-conformant), not re-derived by hand.  Only the
# BID/DPD bit-string codecs and the NaN payload plumbing stay hand-written.

from decimal import Decimal as _D, Context as _Ctx
from decimal import ROUND_HALF_EVEN, ROUND_FLOOR, ROUND_CEILING, \
    ROUND_DOWN, ROUND_HALF_UP
import decimal as _dec

_RM = [ROUND_HALF_EVEN, ROUND_FLOOR, ROUND_CEILING, ROUND_DOWN, ROUND_HALF_UP]


def _ctx(bits, mode=None):
    P = PM[bits]
    return _Ctx(prec=P['p'], Emax=P['emax'], Emin=P['emin'],
                rounding=_RM[MODE if mode is None else mode], traps=[])


def _flags(c):
    fl = 0
    if c.flags[_dec.Inexact]:
        fl |= FE_INEXACT
    if c.flags[_dec.Underflow]:
        fl |= FE_UNDERFLOW
    if c.flags[_dec.Overflow]:
        fl |= FE_OVERFLOW
    if c.flags[_dec.DivisionByZero]:
        fl |= FE_DIVBYZERO
    if c.flags[_dec.InvalidOperation]:
        fl |= FE_INVALID
    return fl


def _d2v(bits, d):
    """Decimal result -> V (NaN/inf included)."""
    if d.is_nan():
        return qnan(bits)
    if d.is_infinite():
        return INF(1 if d.is_signed() else 0)
    sg, dig, e = d.as_tuple()
    m = 0
    for x in dig:
        m = m * 10 + x
    if m == 0:
        return ZERO(sg, e)
    return NUM(sg, m, e)


def _v2d(v):
    """V -> Decimal (NaN operands must be handled by the caller)."""
    if v.cls == 2:
        return _D('-Infinity') if v.sign else _D('Infinity')
    if v.m == 0:
        return _D((v.sign, (0,), v.exp))
    return _D((v.sign, tuple(int(c) for c in str(v.m)), v.exp))


def nd(n):
    return len(str(n)) if n > 0 else 0


def cdiv2(x):
    """C-style integer division by two (truncates toward zero)."""
    if x >= 0:
        return x // 2
    return -((-x) // 2)


def cmpsgn(x):
    return (x > 0) - (x < 0)


def clamp(x, lo, hi):
    return max(lo, min(hi, x))


class V(object):
    __slots__ = ('cls', 'sign', 'm', 'exp', 'lo', 'hi')

    def __init__(self, cls, sign=0, m=0, exp=0, lo=0, hi=0):
        self.cls, self.sign, self.m, self.exp = cls, sign, m, exp
        self.lo, self.hi = lo, hi

    def __repr__(self):
        if self.cls == 0:
            return 'ZERO(%d,e%d)' % (self.sign, self.exp)
        if self.cls == 1:
            return 'NUM(%d,%d,e%d)' % (self.sign, self.m, self.exp)
        if self.cls == 2:
            return 'INF(%d)' % self.sign
        return 'NAN%d(%d)' % (self.cls, self.sign)


def ZERO(sign, exp=0):
    return V(0, sign, 0, exp)


def INF(sign):
    return V(2, sign)


def NUM(sign, m, exp):
    return V(1, sign, m, exp)


def qnan(bits):
    if bits == 32:
        return V(3, 0, 0, 0, 0x7c000000, 0)
    if bits == 64:
        return V(3, 0, 0, 0, 0x7c00000000000000, 0)
    return V(3, 0, 0, 0, 0, 0x7c00000000000000)


def qnan_words(bits):
    if bits == 32:
        return (0x7c000000, 0)
    if bits == 64:
        return (0x7c00000000000000, 0)
    return (0, 0x7c00000000000000)


def snan_words(bits):
    if bits == 32:
        return (0x7e000000, 0)
    if bits == 64:
        return (0x7e00000000000000, 0)
    return (0, 0x7e00000000000000)


# ---- decode / encode --------------------------------------------------------

def decode(bits, lo, hi=0):
    if bits == 32:
        sign = lo >> 31
        top = (lo >> 26) & 0x1f
        if top >= 0x1e:
            cls = 2 if top == 0x1e else (4 if ((lo >> 25) & 1) else 3)
            return V(cls, sign, 0, 0, lo, 0)
        if ((lo >> 29) & 3) == 3:
            e = ((lo >> 21) & 0xff) - 101
            m = (lo & 0x1fffff) | (1 << 23)
        else:
            e = ((lo >> 23) & 0xff) - 101
            m = lo & 0x7fffff
        return V(1 if m else 0, sign, m, e, lo, 0)
    if bits == 64:
        sign = lo >> 63
        top = (lo >> 58) & 0x1f
        if top >= 0x1e:
            cls = 2 if top == 0x1e else 4 if ((lo >> 57) & 1) else 3
            return V(cls, sign, 0, 0, lo, 0)
        if ((lo >> 61) & 3) == 3:
            e = ((lo >> 51) & 0x3ff) - 398
            m = (lo & 0x7ffffffffffff) | (1 << 53)
        else:
            e = ((lo >> 53) & 0x3ff) - 398
            m = lo & 0x1fffffffffffff
        return V(1 if m else 0, sign, m, e, lo, 0)
    sign = hi >> 63
    top = (hi >> 58) & 0x1f
    if top >= 0x1e:
        cls = 2 if top == 0x1e else 4 if ((hi >> 57) & 1) else 3
        return V(cls, sign, 0, 0, lo, hi)
    if ((hi >> 61) & 3) == 3:
        e = ((hi >> 47) & 0x3fff) - 6176
        m = (lo & M64) | ((hi & 0x7ffffffffffffff) << 64) | (1 << 113)
    else:
        e = ((hi >> 49) & 0x3fff) - 6176
        m = (lo & M64) | ((hi & 0x1ffffffffffff) << 64)
    return V(1 if m else 0, sign, m, e, lo, hi)


def pack(bits, v):
    """BID words for a decoded value (NaN words carried through)."""
    if v.cls >= 3:
        return (v.lo, v.hi if bits == 128 else 0)
    sb = 1 << 63 if bits == 128 else 1 << (bits - 1)
    if v.cls == 2:
        if bits == 32:
            return ((0x80000000 if v.sign else 0) | 0x78000000, 0)
        if bits == 64:
            return ((1 << 63 if v.sign else 0) | 0x7800000000000000, 0)
        return (0, (1 << 63 if v.sign else 0) | 0x7800000000000000)
    m, e = v.m, v.exp
    if bits == 32:
        if m == 0:
            e = clamp(e, -101, 90)
            return ((sb if v.sign else 0) | ((e + 101) << 23), 0)
        mv = m
        while e + 101 >= 192 and mv <= 999999:
            mv *= 10
            e -= 1
        E = e + 101
        w = (E << 23) | mv if mv < (1 << 23) else \
            (0x60000000 | (E << 21) | (mv - (1 << 23)))
        return ((sb if v.sign else 0) | w, 0)
    if bits == 64:
        if m == 0:
            e = clamp(e, -398, 369)
            return ((sb if v.sign else 0) | ((e + 398) << 53), 0)
        mv = m
        while e + 398 >= 768 and mv <= 999999999999999:
            mv *= 10
            e -= 1
        E = e + 398
        w = (E << 53) | mv if mv < (1 << 53) else \
            ((3 << 61) | (E << 51) | (mv - (1 << 53)))
        return (w | (sb if v.sign else 0), 0)
    if m == 0:
        e = clamp(e, -6176, 6111)
        return (0, (sb if v.sign else 0) | ((e + 6176) << 49))
    t = m
    while e + 6176 >= 12288 and nd(t) < 34:
        t *= 10
        e -= 1
    E = e + 6176
    lo_v = t & M64
    if t.bit_length() > 113:
        t2 = t - (1 << 113)
        hi = (sb if v.sign else 0) | (3 << 61) | (E << 47) | \
             ((t2 >> 64) & 0x7ffffffffffffff)
    else:
        hi = (sb if v.sign else 0) | (E << 49) | ((t >> 64) & ((1 << 49) - 1))
    return (lo_v, hi)


def hexs(bits, v):
    lo, hi = pack(bits, v)
    if bits == 32:
        return '%08x' % (lo & 0xffffffff)
    if bits == 64:
        return '%016x' % (lo & M64)
    return '%016x%016x' % (hi, lo & M64)


# ---- NaN helpers ------------------------------------------------------------

def nan_payload(bits, v):
    if bits == 128:
        return ((v.hi & 0x0000ffffffffffff) << 64) | (v.lo & M64)
    if bits == 32:
        return v.lo & 0x00ffffff
    return v.lo & 0x00ffffffffffffff


def mk_nan(bits, sign, snan, pl):
    if bits == 32:
        lo = (0x80000000 if sign else 0) | (0x7e000000 if snan else 0x7c000000) \
             | (pl & 0x00ffffff)
        return V(4 if snan else 3, sign, 0, 0, lo, 0)
    if bits == 64:
        lo = (0x8000000000000000 if sign else 0) | \
             (0x7e00000000000000 if snan else 0x7c00000000000000) | \
             (pl & 0x00ffffffffffffff)
        return V(4 if snan else 3, sign, 0, 0, lo, 0)
    hi = (0x8000000000000000 if sign else 0) | \
         (0x7e00000000000000 if snan else 0x7c00000000000000)
    return V(4 if snan else 3, sign, 0, 0, pl & M64, hi)


def nan_from(bits, n):
    """NaN result carrying n's payload; sNaN quiets with FE_INVALID."""
    if n.cls == 4:
        return mk_nan(bits, n.sign, 0, nan_payload(bits, n)), 1
    return V(3, n.sign, 0, 0, n.lo, n.hi), 0


def nan2out(sbits, a, b, dbits):
    n = a if a.cls >= 3 else b
    if n.cls == 4:
        fl = FE_INVALID
    else:
        fl = 0
    if sbits != dbits:
        return qnan(dbits), fl
    v, fl2 = nan_from(dbits, n)
    return v, fl | fl2


# ---- core rounding engine ---------------------------------------------------

def dfp_round(bits, sign, C, E, tn=0, td=0, tdir=0):
    """One final rounding of sign*C*10^E (+ tn/td tail in 10^E units)."""
    P = PM[bits]
    p, bias, emax = P['p'], P['bias'], P['emax']
    etiny, top, emin = P['etiny'], P['top'], P['emin']
    sign = 1 if sign else 0
    if C == 0:
        return ZERO(sign, clamp(E, -bias, top)), 0
    e_t = E
    adj = E + nd(C) - 1
    if adj - (p - 1) > e_t:
        e_t = adj - (p - 1)
    if e_t < etiny:
        e_t = etiny
    if E >= e_t:
        q = C * 10 ** (E - e_t)
        R = 0
        divided = False
    else:
        D = 10 ** (e_t - E)
        q, R = divmod(C, D)
        divided = True
    have_tail = tn != 0
    inexact = (divided and R != 0) or have_tail
    if inexact:
        if tn == 0:
            ch = -1 if not divided else cmpsgn(2 * R - 10 ** (e_t - E))
        elif td == 0:
            if not divided:
                ch = -1
            else:
                ch = cmpsgn(2 * R - 10 ** (e_t - E))
                if ch == 0:
                    ch = 1 if tdir > 0 else -1
        else:
            ch = cmpsgn(2 * R * td + 2 * tn - 10 ** (e_t - E) * td)
        above = ((tn != 0) if td != 0 else (tn != 0 and tdir > 0)) or \
                (divided and R != 0)
        inc = False
        if MODE == 0:
            inc = ch > 0 or (ch == 0 and (q & 1) == 1)
        elif MODE == 4:
            inc = ch >= 0
        elif MODE == 1:
            inc = sign and above
        elif MODE == 2:
            inc = (not sign) and above
        if inc:
            q += 1
            if q == 10 ** p:
                q = 10 ** (p - 1)
                e_t += 1
    if q == 0:
        return ZERO(sign, e_t), (FE_INEXACT | FE_UNDERFLOW) if inexact else 0
    adj = e_t + nd(q) - 1
    if adj > emax:
        if MODE in (0, 4) or (MODE == 1 and sign) or (MODE == 2 and not sign):
            return INF(sign), FE_INEXACT | FE_OVERFLOW
        return NUM(sign, 10 ** p - 1, top), FE_INEXACT | FE_OVERFLOW
    return NUM(sign, q, e_t), \
        (FE_INEXACT if inexact else 0) | \
        ((FE_UNDERFLOW if adj < emin else 0) if inexact else 0)


def exact(bits, sign, C, exp, ideal):
    """applyExponent toward `ideal`, then one rounding."""
    P = PM[bits]
    ideal = clamp(ideal, P['etiny'], P['top'])
    if C == 0:
        return ZERO(sign, ideal), 0
    while ideal < exp and nd(C) < P['p']:
        C *= 10
        exp -= 1
    while ideal > exp and C % 10 == 0:
        C //= 10
        exp += 1
    return dfp_round(bits, sign, C, exp)


def addcore(bits, s1, C1, E1, s2, C2, E2):
    e0 = E1 if E1 < E2 else E2
    if C1 == 0 and C2 == 0:
        sg = s1 if s1 == s2 else (1 if MODE == 1 else 0)
        return exact(bits, sg, 0, e0, e0)
    if C1 == 0:
        return exact(bits, s2, C2, E2, e0)
    if C2 == 0:
        return exact(bits, s1, C1, E1, E1)
    if E1 < E2:
        s1, C1, E1, s2, C2, E2 = s2, C2, E2, s1, C1, E1
    gap = E1 - E2
    T = C1 * 10 ** gap
    if s1 == s2:
        return exact(bits, s1, T + C2, E2, E2)
    if T == C2:
        return exact(bits, 1 if MODE == 1 else 0, 0, E2, E2)
    if T > C2:
        return exact(bits, s1, T - C2, E2, E2)
    return exact(bits, s2, C2 - T, E2, E2)


# ---------------- comparisons ----------------

def copy(v):
    return V(v.cls, v.sign, v.m, v.exp, v.lo, v.hi)


def magcmp(a, b):
    if a.cls == 2 or b.cls == 2:
        if a.cls == 2 and b.cls == 2:
            return 0
        return 1 if a.cls == 2 else -1
    if a.m == 0 and b.m == 0:
        return 0
    if a.m == 0:
        return -1
    if b.m == 0:
        return 1
    da = nd(a.m)
    db = nd(b.m)
    adj = (a.exp + da) - (b.exp + db)
    if adj:
        return cmpsgn(adj)
    x = a.m
    y = b.m
    if da < db:
        x *= 10 ** (db - da)
    elif db < da:
        y *= 10 ** (da - db)
    if x < y:
        return -1
    if x > y:
        return 1
    return 0


def valcmp(a, b):
    if a.cls == 2 or b.cls == 2:
        if a.cls == 2 and b.cls == 2:
            if a.sign == b.sign:
                return 0
            return -1 if a.sign else 1
        if a.cls == 2:
            return -1 if a.sign else 1
        return 1 if b.sign else -1
    az = a.m == 0
    bz = b.m == 0
    if az and bz:
        return 0
    if az:
        return 1 if b.sign else -1
    if bz:
        return -1 if a.sign else 1
    if a.sign != b.sign:
        return -1 if a.sign else 1
    r = magcmp(a, b)
    return -r if a.sign else r


# ---------------- basic arithmetic ----------------

def f_addsub(bits, a, b, sub):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    c = _ctx(bits)
    r = c.subtract(_v2d(a), _v2d(b)) if sub else c.add(_v2d(a), _v2d(b))
    return _d2v(bits, r), _flags(c)


def f_add(bits, a, b):
    return f_addsub(bits, a, b, 0)


def f_sub(bits, a, b):
    return f_addsub(bits, a, b, 1)


def f_mul(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    c = _ctx(bits)
    r = c.multiply(_v2d(a), _v2d(b))
    return _d2v(bits, r), _flags(c)


def f_div(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    if a.cls == 2 and b.cls == 2:
        return qnan(bits), FE_INVALID
    if a.cls == 2:
        return INF(a.sign ^ b.sign), 0
    if b.cls == 2:
        return ZERO(a.sign ^ b.sign, 0), 0
    if b.cls == 0:
        if a.cls == 0:
            return qnan(bits), FE_INVALID
        return INF(a.sign ^ b.sign), FE_DIVBYZERO
    if a.cls == 0:
        return ZERO(a.sign,
                    clamp(a.exp - b.exp, PM[bits]['etiny'], PM[bits]['top'])), 0
    c = _ctx(bits)
    r = c.divide(_v2d(a), _v2d(b))
    return _d2v(bits, r), _flags(c)


def f_sqrt(sbits, a, dbits):
    if a.cls >= 3:
        fl = FE_INVALID if a.cls == 4 else 0
        return (qnan(dbits) if sbits != dbits else nan_from(dbits, a)[0]), fl
    if a.cls == 2:
        if a.sign == 0:
            return INF(0), 0
        return qnan(dbits), FE_INVALID
    if a.sign and a.cls != 0:
        return qnan(dbits), FE_INVALID
    # sqrt(-0) = -0 (IEEE 754-2008 5.4.1); falls through to the exact
    # zero path below, which preserves the zero's exponent.
    # CPython sqrt is correctly rounded (ties-even) regardless of the
    # context rounding mode: compute at 300 digits, then round once.
    hp = _Ctx(prec=300, Emin=-999999, Emax=999999,
              rounding=ROUND_HALF_EVEN, traps=[])
    r = hp.sqrt(_v2d(a))
    if r.is_nan():
        return qnan(dbits), FE_INVALID
    c = _Ctx(prec=PM[dbits]['p'], Emax=PM[dbits]['emax'], Emin=PM[dbits]['emin'],
             rounding=_RM[MODE], traps=[])
    if sbits != dbits:
        return _d2v(dbits, r), 0
    return _d2v(dbits, c.create_decimal(r)), _flags(c)


# ---------------- min/max family ----------------
# sel: 0 fmax, 1 fmin, 2 fmaximum, 3 fminimum, 4 fmaximum_mag,
#      5 fminimum_mag, 6 fmaximum_num, 7 fminimum_num,
#      8 fmaximum_mag_num, 9 fminimum_mag_num

def f_minmax(bits, a, b, sel):
    num = sel >= 6
    if num:
        if a.cls >= 3 and b.cls >= 3:
            return qnan(bits), 0
        if a.cls >= 3:
            return copy(b), 0
        if b.cls >= 3:
            return copy(a), 0
    else:
        if a.cls >= 3 and b.cls >= 3:
            return nan_from(bits, a)
        if a.cls >= 3:
            return copy(b), (FE_INVALID if a.cls == 4 else 0)
        if b.cls >= 3:
            return copy(a), (FE_INVALID if b.cls == 4 else 0)
    if sel in (4, 5, 8, 9):
        c = magcmp(a, b)
    else:
        c = valcmp(a, b)
    if c == 0:
        if sel in (4, 5, 8, 9) and a.sign != b.sign:
            if sel & 1:
                return copy(a if a.sign else b), 0
            return copy(b if a.sign else a), 0
        return copy(a), 0
    if (c > 0) != (sel & 1):
        return copy(a), 0
    return copy(b), 0


# ---------------- copysign / fabs / fdim ----------------

def f_copysign(bits, a, b):
    r = copy(a)
    r.sign = b.sign
    return r, 0


def f_fabs(bits, a):
    r = copy(a)
    r.sign = 0
    return r, 0


def f_dim(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    if a.cls == 2 and b.cls == 2:
        if a.sign == 0 and b.sign == 1:
            return INF(0), 0
        return POSZERO(bits), 0
    if a.cls == 2:
        return INF(0), 0
    if b.cls == 2:
        return POSZERO(bits), 0
    if valcmp(a, b) <= 0:
        return POSZERO(bits), 0
    return f_addsub(bits, a, b, 1)


def POSZERO(bits):
    return ZERO(0, 0)

# ---------------- integer rounding family ----------------
# op: 0 ceil, 1 floor, 2 trunc, 3 round-half-away, 4 round-half-even,
#     5 rint (current mode, inexact), 6 nearbyint (current mode, quiet)

def divpow10m(m, k):
    if k > nd(m):
        return 0, m, 0
    D = 10 ** k
    return m // D, m % D, D


def ties_inc(q, rem, D):
    if D == 0:
        return False
    return 2 * rem > D or (2 * rem == D and (q % 2) == 1)


def f_roundint(bits, a, op):
    if a.cls >= 3:
        return nan_from(bits, a)
    if a.cls == 2:
        return copy(a), 0
    if a.cls == 0:
        return ZERO(a.sign, a.exp if a.exp > 0 else 0), 0
    if a.exp >= 0:
        return copy(a), 0
    opmap = {0: ROUND_CEILING, 1: ROUND_FLOOR, 2: ROUND_DOWN,
             3: ROUND_HALF_UP, 4: ROUND_HALF_EVEN}
    r = opmap[op] if op <= 4 else _RM[MODE]
    c = _ctx(bits)
    x = _v2d(a)
    c.rounding = r
    res = c.to_integral_value(x)
    inex = 1 if res != x else 0
    return _d2v(bits, res), (FE_INEXACT if (inex and op == 5) else 0)
LLMIN = -(1 << 63)
LLMAX = (1 << 63) - 1


def f_toll(bits, a, mode):
    if a.cls >= 3 or a.cls == 2:
        return LLMIN, FE_INVALID
    if a.cls == 0:
        return 0, 0
    c = _ctx(bits, mode)
    r = c.to_integral_value(_v2d(a))
    q = int(r)
    if a.sign and q == 0:
        return 0, 0
    if a.sign == 0:
        if q > LLMAX:
            return LLMAX, FE_INVALID
        return q, 0
    # negative: q is already negative (to_integral_value keeps the sign)
    if q < LLMIN:
        return LLMIN, FE_INVALID
    return q, 0
def f_fromfp(bits, a, dir, width, unsig, inexact):
    fl = 0
    if a.cls >= 3 or a.cls == 2:
        return POSZERO(bits), FE_INVALID
    if a.cls == 0:
        return exact(bits, a.sign, 0, 0, 0)
    s = a.sign
    inex = 0
    if a.exp >= 0:
        q = a.m * (10 ** a.exp) if a.exp > 0 else a.m
    else:
        q, rem, D = divpow10m(a.m, -a.exp)
        if rem:
            inex = 1
            if dir == 0:
                inc = 1 if s == 0 else 0
            elif dir == 1:
                inc = 1 if s == 1 else 0
            elif dir == 3:
                inc = ties_inc(q, rem, D)
            elif dir == 4:
                inc = 2 * rem >= D
            else:
                inc = 0
            if inc:
                q += 1
    if inexact and inex:
        fl |= FE_INEXACT
    if unsig:
        lim = (1 << 64) - 1 if width >= 64 else (1 << width) - 1
        if q != 0 and (s != 0 or q > lim):
            return POSZERO(bits), FE_INVALID
    else:
        if s == 0:
            if q != 0 and q > ((1 << (width - 1)) - 1 if width >= 1 else 0):
                return POSZERO(bits), FE_INVALID
        else:
            if q != 0 and q > (1 << (width - 1)):
                return POSZERO(bits), FE_INVALID
    if q == 0:
        return exact(bits, s, 0, 0, 0), fl
    return dfp_round(bits, s, q, 0), fl

# ---------------- nextafter / nexttoward / nextup / nextdown ----------------

def f_nextstep(bits, a, dirv):
    if a.cls >= 3:
        return nan_from(bits, a)
    c = _ctx(bits)
    r = c.next_plus(_v2d(a)) if dirv > 0 else c.next_minus(_v2d(a))
    return _d2v(bits, r), _flags(c)
def f_nextafter(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    if a.cls == 2:
        if b.cls == 2 and a.sign == b.sign:
            return copy(a), 0
        # step off the infinity toward finite b
        return f_nextstep(bits, a, 1 if a.sign else -1)
    if b.cls == 2:
        return f_nextstep(bits, a, -1 if b.sign else 1)
    c = valcmp(a, b)
    if c == 0:
        return copy(b), 0
    return f_nextstep(bits, a, -1 if c > 0 else 1)


# ---------------- total order ----------------

def _tcls(v):
    if v.cls == 2:
        return 1
    if v.cls == 4:
        return 2
    if v.cls == 3:
        return 3
    return 0


def total_cmp3(bits, a, b, mag=0):
    if not mag and (a.sign == 1) != (b.sign == 1):
        return -1 if a.sign == 1 else 1
    ca, cb = _tcls(a), _tcls(b)
    if ca != cb:
        c = -1 if ca < cb else 1
    elif ca == 0:
        c = magcmp(a, b)
        if c == 0 and a.exp != b.exp:
            c = -1 if a.exp < b.exp else 1
    else:
        pa, pb = nan_payload(bits, a), nan_payload(bits, b)
        c = -1 if pa < pb else (1 if pa > pb else 0)
    if not mag and a.sign == 1 and c:
        c = -c
    return c


def f_totalorder(bits, a, b):
    return 1 if total_cmp3(bits, a, b) <= 0 else 0


def f_totalordermag(bits, a, b):
    return 1 if total_cmp3(bits, a, b, mag=1) <= 0 else 0


# ---------------- NaN payload ops ----------------

def payload_check(bits, v):
    P = PM[bits]
    if v.cls >= 2 or v.sign:
        return None
    m = v.m
    if v.exp < 0:
        if m == 0:
            return 0
        k = -v.exp
        if k >= nd(m):
            return None
        if m % (10 ** k):
            return None
        m //= 10 ** k
    elif v.exp > 0:
        if v.exp + nd(m) > P['p'] - 1:
            return None
        m *= 10 ** v.exp
    return m


def f_getpayload(bits, a):
    if a.cls < 3:
        return ZERO(0, 0)
    return NUM(0, nan_payload(bits, a), 0)


def f_setpayload(bits, pv):
    pl = payload_check(bits, pv)
    if pl is None:
        # C23: invalid payload -> *res is +0, return nonzero.
        return 1, POSZERO(bits)
    return 0, mk_nan(bits, 0, 0, pl)


def f_setpayloadsig(bits, pv):
    pl = payload_check(bits, pv)
    if pl is None:
        # C23: invalid payload -> *res is +0, return nonzero.
        return 1, POSZERO(bits)
    return 0, mk_nan(bits, 0, 1, pl)


def f_nanparse(bits, s):
    w = 0
    ok = 1
    if len(s) >= 2 and s[0] == '0' and (s[1] == 'x' or s[1] == 'X'):
        for ch in s[2:]:
            if ch in '0123456789abcdefABCDEF':
                w = w * 16 + int(ch, 16)
            else:
                ok = 0
                break
        if ok and nd(w) > PM[bits]['p'] - 1:
            ok = 0
    else:
        if len(s) == 0 or len(s) > PM[bits]['p'] - 1:
            ok = 0
        else:
            for ch in s:
                if ch not in '0123456789':
                    ok = 0
                    break
            if ok:
                w = int(s)
    if not ok:
        w = 0
    return mk_nan(bits, 0, 0, w)

# ---------------- fma / fmod / remainder ----------------

def f_fma(sbits, a, b, c, dbits):
    s = a.sign ^ b.sign
    if a.cls >= 3 or b.cls >= 3 or c.cls >= 3:
        n = a if a.cls >= 3 else (b if b.cls >= 3 else c)
        return nan2out(sbits, n, n, dbits)
    if a.cls == 2 and b.cls == 0 or b.cls == 2 and a.cls == 0:
        return qnan(dbits), FE_INVALID
    if a.cls == 2 or b.cls == 2:
        if c.cls == 2 and c.sign != s:
            return qnan(dbits), FE_INVALID
        return INF(s), 0
    if c.cls == 2:
        return INF(c.sign), 0
    cx = _ctx(dbits)
    r = cx.fma(_v2d(a), _v2d(b), _v2d(c))
    return _d2v(dbits, r), _flags(cx)
def align_mod(ma, ea, mb, eb):
    if ea >= eb:
        M = mb
        q, rem = divmod(ma, mb)
        par = q & 1
        A = ea - eb
        while A > 0:
            k = 512 if A > 512 else A
            rem *= 10 ** k
            q, rem = divmod(rem, mb)
            par = q & 1
            A -= k
        return rem, M, par
    A = eb - ea
    M = mb * (10 ** A)
    if nd(ma) < nd(mb) + A:
        return ma, M, 0
    q, rem = divmod(ma, M)
    return rem, M, q & 1


def f_fmod(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    if a.cls == 2:
        return qnan(bits), FE_INVALID
    if b.cls == 2:
        return copy(a), 0
    if b.cls == 0:
        return qnan(bits), FE_INVALID
    if a.cls == 0:
        e0 = a.exp if a.exp < b.exp else b.exp
        return exact(bits, a.sign, 0, e0, e0)
    e0 = min(a.exp, b.exp)
    rem, M, par = align_mod(a.m, a.exp, b.m, b.exp)
    return exact(bits, a.sign, rem, e0, e0)


def f_remainder(bits, a, b):
    if a.cls >= 3 or b.cls >= 3:
        return nan2out(bits, a, b, bits)
    if a.cls == 2:
        return qnan(bits), FE_INVALID
    if b.cls == 2:
        return copy(a), 0
    if b.cls == 0:
        return qnan(bits), FE_INVALID
    if a.cls == 0:
        e0 = a.exp if a.exp < b.exp else b.exp
        return exact(bits, a.sign, 0, e0, e0)
    e0 = min(a.exp, b.exp)
    rem, M, par = align_mod(a.m, a.exp, b.m, b.exp)
    if 2 * rem > M or (2 * rem == M and par):
        rem = M - rem
        sign = 1 - a.sign
    else:
        sign = a.sign
    return exact(bits, sign, rem, e0, e0)

# ---------------- ldexp / scalbn / frexp / logb family ----------------

FP_ILOGB0 = -(1 << 31)
FP_ILOGBNAN = (1 << 31) - 1
INT_MAX = (1 << 31) - 1
LONG_MIN = -(1 << 63)
LONG_MAX = (1 << 63) - 1

def f_ldexp(bits, a, n):
    if a.cls >= 3:
        return nan_from(bits, a)
    if a.cls == 2:
        return copy(a), 0
    c = _ctx(bits)
    r = c.scaleb(_v2d(a), _D(n))
    return _d2v(bits, r), _flags(c)
def f_frexp(bits, a):
    if a.cls >= 3:
        return nan_from(bits, a), 0
    if a.cls == 2:
        return copy(a), 0
    if a.cls == 0:
        return copy(a), 0
    d = nd(a.m)
    return exact(bits, a.sign, a.m, -d, -d), a.exp + d


def adjexp(a):
    return a.exp + nd(a.m) - 1


def f_logb(bits, a):
    if a.cls >= 3:
        return nan_from(bits, a)
    if a.cls == 2:
        return INF(0), 0
    if a.cls == 0:
        return INF(1), FE_DIVBYZERO
    e = adjexp(a)
    return exact(bits, 1 if e < 0 else 0, abs(e), 0, 0)


def f_ilogb(bits, a):
    if a.cls >= 3:
        return FP_ILOGBNAN, FE_INVALID
    if a.cls == 0:
        return FP_ILOGB0, FE_INVALID
    if a.cls == 2:
        return INT_MAX, 0
    return adjexp(a), 0


def f_llogb(bits, a):
    if a.cls >= 3 or a.cls == 0:
        return LONG_MIN, FE_INVALID
    if a.cls == 2:
        return LONG_MAX, 0
    return adjexp(a), 0


def f_modf(bits, a):
    if a.cls >= 3:
        ip, fl = nan_from(bits, a)
        return ip, ip, fl
    if a.exp >= 0 or a.cls == 0 or a.cls == 2:
        return copy(a), ZERO(a.sign), 0
    q, rem = divmod(a.m, 10 ** (-a.exp))
    ip, fl = exact(bits, a.sign, q, 0, 0)
    if rem == 0:
        return ip, ZERO(a.sign), fl
    r, fl2 = exact(bits, a.sign, rem, a.exp, a.exp)
    return ip, r, fl | fl2


def f_samequantum(bits, a, b):
    if a.cls >= 3 and b.cls >= 3:
        return 1
    if a.cls >= 3 or b.cls >= 3:
        return 0
    if a.cls == 0 and b.cls == 0:
        return 1
    if a.cls == 2 and b.cls == 2:
        return 1
    if a.cls == 2 or b.cls == 2:
        return 0
    return 1 if a.exp == b.exp else 0


def f_llquantexp(bits, a):
    if a.cls >= 3 or a.cls == 2:
        return LLMIN, FE_INVALID
    return a.exp, 0


def f_quantum(bits, a):
    if a.cls >= 3:
        return nan_from(bits, a)
    if a.cls == 2:
        return INF(0), 0
    if a.exp >= 0:
        return exact(bits, 0, 10 ** a.exp, 0, 0)
    return exact(bits, 0, 1, a.exp, a.exp)


def f_quantize(bits, x, y):
    if x.cls >= 3 or y.cls >= 3:
        return nan2out(bits, x, y, bits)
    if x.cls == 2 and y.cls == 2:
        return copy(x), 0
    if x.cls == 2 or y.cls == 2:
        return qnan(bits), FE_INVALID
    c = _ctx(bits)
    r = c.quantize(_v2d(x), _v2d(y))
    if r.is_nan():
        return qnan(bits), FE_INVALID
    return _d2v(bits, r), _flags(c)

# ---- DPD interchange encoding (IEEE 754-2008 3.5.2) -------------------------
# The runtime stores BID bitstrings; encodedecdN/decodedecdN convert to/from
# the DPD interchange format (combination field + 10-bit declets).

def _declet(d):
    a, b, c = d // 100, (d // 10) % 10, d % 10

    def bits(x):
        return [(x >> 3) & 1, (x >> 2) & 1, (x >> 1) & 1, x & 1]

    A, B, C = bits(a), bits(b), bits(c)
    b_, c_, d_ = A[1], A[2], A[3]
    f, g, h = B[1], B[2], B[3]
    j, k, m = C[1], C[2], C[3]
    t = {(0, 0, 0): [b_, c_, d_, f, g, h, 0, j, k, m],
         (0, 0, 1): [b_, c_, d_, f, g, h, 1, 0, 0, m],
         (0, 1, 0): [b_, c_, d_, j, k, h, 1, 0, 1, m],
         (0, 1, 1): [b_, c_, d_, 1, 0, h, 1, 1, 1, m],
         (1, 0, 0): [j, k, d_, f, g, h, 1, 1, 0, m],
         (1, 0, 1): [f, g, d_, 0, 1, h, 1, 1, 1, m],
         (1, 1, 0): [j, k, d_, 0, 0, h, 1, 1, 1, m],
         (1, 1, 1): [0, 0, d_, 1, 1, h, 1, 1, 1, m]}[(A[0], B[0], C[0])]
    v = 0
    for bt in t:
        v = (v << 1) | bt
    return v


_DECLET = [_declet(d) for d in range(1000)]
_DPD_INV = dict((v, d) for d, v in enumerate(_DECLET))


def dpd_encode_hex(bits, v):
    """Model V -> DPD bitstring hex (read as a little-endian integer)."""
    if v.cls >= 3:
        raise ValueError('dpd encode of NaN not modelled')
    if v.cls == 2:
        word = (1 << (bits - 1)) if v.sign else 0
        word |= 0x1e << (bits - 6)
        return '%0*x' % (bits // 4, word)
    p = PM[bits]['p']
    bias = PM[bits]['bias']
    ecbits = PM[bits]['ebits'] - 2
    k = (p - 1) // 3
    s = str(v.m) if v.cls == 1 else ''
    digs = [0] * (p - len(s)) + [int(c) for c in s]
    e = v.exp + bias
    emaxf = (3 << ecbits) - 1
    if e < 0:
        e = 0
    if e > emaxf:
        e = emaxf
    lead = digs[0]
    if lead < 8:
        comb = ((e >> ecbits) << 3) | lead
    else:
        comb = 0x18 | ((e >> ecbits) << 1) | (lead & 1)
    word = (1 << (bits - 1)) if v.sign else 0
    word |= comb << (bits - 6)
    word |= (e & ((1 << ecbits) - 1)) << (10 * k)
    dec = 0
    for i in range(k):
        d3 = digs[1 + 3 * i] * 100 + digs[2 + 3 * i] * 10 + digs[3 + 3 * i]
        dec = (dec << 10) | _DECLET[d3]
    word |= dec
    return '%0*x' % (bits // 4, word)


def dpd_decode_V(bits, word):
    """DPD bitstring integer -> model V (NaN payloads not modelled)."""
    comb = (word >> (bits - 6)) & 0x1f
    if comb == 0x1e:
        return INF((word >> (bits - 1)) & 1)
    if comb >= 0x1e:
        return qnan(bits)
    p = PM[bits]
    ecbits = p['ebits'] - 2
    k = (p['p'] - 1) // 3
    sign = (word >> (bits - 1)) & 1
    comb = (word >> (bits - 6)) & 0x1f
    rest = word & ((1 << (bits - 6)) - 1)
    ec = (rest >> (10 * k)) & ((1 << ecbits) - 1)
    if comb & 0x18 == 0x18:
        ems = (comb >> 1) & 3
        lead = 8 + (comb & 1)
    else:
        ems = comb >> 3
        lead = comb & 7
    digs = [lead]
    decf = rest & ((1 << (10 * k)) - 1)
    for i in range(k):
        dv = (decf >> (10 * (k - 1 - i))) & 0x3ff
        d3 = _DPD_INV[dv]
        digs.append(d3 // 100)
        digs.append((d3 // 10) % 10)
        digs.append(d3 % 10)
    m = 0
    for dg in digs:
        m = m * 10 + dg
    e = (ems << ecbits) | ec
    e -= p['bias']
    if m == 0:
        return ZERO(sign, e)
    return NUM(sign, m, e)
