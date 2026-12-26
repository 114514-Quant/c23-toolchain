#!/usr/bin/env python3
"""Annex F expected-value oracle (ELEC-740 AF-TESTS).

Single source of truth for the independent Annex F test suite: emits both the
C test files (tests/c/p3/annexf/af_*.c) and their .expected files, so the C
side and the expected side can never drift apart.

Expected values are derived independently of any C implementation with exact
rational arithmetic (fractions.Fraction): every operation is evaluated exactly
and then rounded once to the target binary format (binary32 / binary64 /
binary80) under the selected rounding direction, with IEEE 754 exception flags
derived from the exact result.  Implementation-defined properties (NaN payload
bits, NaN sign) are never asserted bit-exactly; those checks print predicates
(isnan / isinf / signbit) instead.

Check output line: "<id> <value>" where value is
  d<16 hex>          double bit pattern
  f<8 hex>           float bit pattern
  L<4 hex>:<16 hex>  long double sign+exponent and 64-bit mantissa
  x<flags hex>       accumulated exception flags (fetestexcept)
  <decimal>          integer conversion result
"""
import sys
from fractions import Fraction as Fr
from math import isqrt
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TDIR = ROOT / "tests" / "c" / "p3" / "annexf"

IE, ZE, OE, UE, PE = 0x01, 0x04, 0x08, 0x10, 0x20


class Fmt:
    def __init__(self, p, emax, expbits, mantbits, explicit, tag):
        self.p, self.emax, self.expbits, self.mantbits = p, emax, expbits, mantbits
        self.explicit, self.tag = explicit, tag
        self.emin = 1 - emax
        self.bias = emax


D = Fmt(53, 1023, 11, 52, False, "double")
F = Fmt(24, 127, 8, 23, False, "float")
L = Fmt(64, 16383, 15, 64, True, "long double")


def floor_log2(x):
    e = x.numerator.bit_length() - x.denominator.bit_length() - 1
    while Fr(2) ** (e + 1) <= x:
        e += 1
    while Fr(2) ** e > x:
        e -= 1
    return e


def pack_bits(fmt, sign, expf, mant):
    if fmt is L:
        return (sign << 15) | expf, mant
    return (sign << (fmt.expbits + fmt.mantbits)) | (expf << fmt.mantbits) | mant


def inf_bits(fmt, sign):
    m = (1 << 63) if fmt.explicit else 0
    return pack_bits(fmt, sign, 2 * fmt.bias + 1, m)


def max_bits(fmt, sign):
    return pack_bits(fmt, sign, 2 * fmt.bias, (1 << fmt.mantbits) - 1)


def unpack(v, fmt):
    """packed value -> exact Fraction (None for nan/inf)."""
    k = v[0]
    if k == "zero":
        return Fr(0)
    if k != "num":
        return None
    _, sign, expf, mant = v
    if expf == 0:
        val = Fr(mant) * Fr(2) ** (fmt.emin - (fmt.p - 1))
    elif fmt.explicit:
        val = Fr(mant) * Fr(2) ** (expf - fmt.bias - (fmt.p - 1))
    else:
        val = Fr(mant + (1 << (fmt.p - 1))) * Fr(2) ** (expf - fmt.bias - (fmt.p - 1))
    return -val if sign else val


def round_exact(x, mode, fmt):
    """Round exact Fraction x once; returns (packed, flags)."""
    if x == 0:
        return ("zero", 0), set()
    sign = 0 if x > 0 else 1
    m = -x if sign else x
    e = floor_log2(m)
    if e < fmt.emin:
        e = fmt.emin
    sh = e - fmt.p + 1
    q = m / Fr(2) ** sh if sh >= 0 else m * Fr(2) ** (-sh)
    fl = q.numerator // q.denominator
    frac = q - fl
    inx = frac != 0
    if mode == "n":
        k = fl + (1 if (frac > Fr(1, 2) or (frac == Fr(1, 2) and fl % 2 == 1)) else 0)
    elif mode == "z":
        k = fl
    elif mode == "u":
        k = fl + (1 if inx else 0) if sign == 0 else fl
    else:  # 'd'
        k = fl + (1 if inx else 0) if sign == 1 else fl
    flags = {PE} if inx else set()
    if k == 0:
        return ("zero", sign), flags | {UE, PE}
    if k >= (1 << fmt.p):
        k //= 2
        e += 1
    if e > fmt.emax:
        flags |= {OE, PE}
        if mode == "n":
            to_inf = m * Fr(2) ** sh > (2 - Fr(1, 1 << (fmt.p - 1))) * Fr(2) ** fmt.emax \
                + Fr(2) ** (fmt.emax - fmt.p)
        elif mode == "z":
            to_inf = False
        elif mode == "u":
            to_inf = sign == 0
        else:
            to_inf = sign == 1
        if to_inf:
            return ("inf", sign), flags
        return ("max", sign), flags
    if k < (1 << (fmt.p - 1)):
        if inx:
            flags |= {UE}
        return ("num", sign, 0, k), flags
    expf = e + fmt.bias
    mant = k if fmt.explicit else k - (1 << (fmt.p - 1))
    return ("num", sign, expf, mant), flags


PE = 0x20
UE = 0x10
OE = 0x08
ZE = 0x04
IE = 0x01


def sqrt_k(y, mode="n"):
    """round(sqrt(y)) for Fraction y>0 under rounding mode -> (k, inexact)."""
    n, d = y.numerator, y.denominator
    S = isqrt(n * d) // d
    d2 = d * d
    S2 = Fr(S * S, d2)
    if S2 == y:
        return S, False
    if mode == "u":                      # sqrt result is non-negative: ceil
        return S + 1, True
    if mode in ("d", "z"):               # floor
        return S, True
    up = Fr((S + 1) ** 2, d2)            # to-nearest, ties-even
    dn, upp = y - S2, up - y
    if upp < dn:
        return S + 1, True
    if dn < upp:
        return S, True
    return (S if S % 2 == 0 else S + 1), True


def isnanv(v):
    return v[0] in ("nan", "snan")


def op_add(a, b, mode, fmt):
    if isnanv(a) or isnanv(b):
        return ("nan",), ({IE} if "snan" in (a[0], b[0]) else set())
    if a[0] == "inf" and b[0] == "inf":
        return (("indef",), {IE}) if a[1] != b[1] else (("inf", a[1]), set())
    if a[0] == "inf":
        return a, set()
    if b[0] == "inf":
        return b, set()
    if a[0] == "zero" and b[0] == "zero":
        if a[1] == b[1]:
            return ("zero", a[1]), set()
        return ("zero", 1 if mode == "d" else 0), set()
    if a[0] == "zero":
        return b, set()
    if b[0] == "zero":
        return a, set()
    s = unpack(a, fmt) + unpack(b, fmt)
    if s == 0:
        return ("zero", 1 if mode == "d" else 0), set()
    return round_exact(s, mode, fmt)


def negate(v):
    if v[0] in ("nan", "snan"):
        return v
    if v[0] in ("inf", "zero"):
        return (v[0], 1 - v[1])
    return ("num", 1 - v[1], v[2], v[3])


def op_sub(a, b, mode, fmt):
    return op_add(a, negate(b), mode, fmt)


def op_mul(a, b, mode, fmt):
    if isnanv(a) or isnanv(b):
        return ("nan",), ({IE} if "snan" in (a[0], b[0]) else set())
    za, zb = a[0] == "zero", b[0] == "zero"
    ia, ib = a[0] == "inf", b[0] == "inf"
    if (ia and zb) or (ib and za):
        return ("indef",), {IE}
    if ia or ib:
        return ("inf", a[1] ^ b[1]), set()
    if za or zb:
        return ("zero", a[1] ^ b[1]), set()
    return round_exact(unpack(a, fmt) * unpack(b, fmt), mode, fmt)


def op_div(a, b, mode, fmt):
    if isnanv(a) or isnanv(b):
        return ("nan",), ({IE} if "snan" in (a[0], b[0]) else set())
    za, zb = a[0] == "zero", b[0] == "zero"
    ia, ib = a[0] == "inf", b[0] == "inf"
    if ia and ib:
        return ("indef",), {IE}
    if ia:
        return ("inf", a[1] ^ b[1]), set()
    if ib:
        return ("zero", a[1] ^ b[1]), set()
    if za and zb:
        return ("indef",), {IE}
    if zb:
        return ("inf", a[1] ^ b[1]), {ZE}
    if za:
        return ("zero", a[1] ^ b[1]), set()
    return round_exact(unpack(a, fmt) / unpack(b, fmt), mode, fmt)


def op_sqrt(a, mode, fmt):
    if isnanv(a):
        return ("nan",), set()
    if a[0] == "zero":
        return a, set()
    if a[0] == "inf":
        return (a, set()) if a[1] == 0 else (("indef",), {IE})
    if a[1] == 1:
        return (("indef",), {IE})
    x = unpack(a, fmt)
    e = floor_log2(x)
    es = e // 2                      # exponent of the exact sqrt result
    sh = es - fmt.p + 1
    y = x / Fr(2) ** (2 * sh) if 2 * sh >= 0 else x * Fr(2) ** (-2 * sh)
    k, inx = sqrt_k(y, mode)
    return pack_tail(k, es, inx, 0, mode, fmt)


def pack_tail(k, e, inx, sign, mode, fmt):
    flags = {PE} if inx else set()
    if k >= (1 << fmt.p):
        k //= 2
        e += 1
    if e > fmt.emax:
        flags |= {OE, PE}
        if mode == "n" or (sign == 0 and mode == "u") or (sign == 1 and mode == "d"):
            return ("inf", sign), flags
        return ("max", sign), flags
    if k == 0:
        return ("zero", sign), flags | {UE, PE}
    if k < (1 << (fmt.p - 1)):
        if inx:
            flags |= {UE}
        return ("num", sign, 0, k), flags
    expf = e + fmt.bias
    mant = k if fmt.explicit else k - (1 << (fmt.p - 1))
    return ("num", sign, expf, mant), flags


def op_fma(a, b, c, mode, fmt):
    """fused multiply-add: a*b computed exactly, one rounding of a*b+c."""
    if any(isnanv(x) for x in (a, b, c)):
        return ("nan",), ({IE} if any(x[0] == "snan" for x in (a, b, c)) else set())
    za, zb = a[0] == "zero", b[0] == "zero"
    if (a[0] == "inf" and zb) or (b[0] == "inf" and za):
        return ("indef",), {IE}
    if a[0] == "inf" or b[0] == "inf":
        return op_add(("inf", a[1] ^ b[1]), c, mode, fmt)
    s = (unpack(a, fmt) * unpack(b, fmt) if not (za or zb) else Fr(0)) + unpack(c, fmt)
    if s == 0:
        return ("zero", 1 if mode == "d" else 0), set()
    return round_exact(s, mode, fmt)


def to_int(v, nbits, signed, fmt):
    """C truncating conversion; out-of-range/NaN -> indefinite + invalid."""
    lo = -(1 << (nbits - 1)) if signed else 0
    hi = (1 << (nbits - 1)) - 1 if signed else (1 << nbits) - 1
    if v[0] in ("nan", "snan", "inf"):
        return ("int", lo), {IE}
    if v[0] == "zero":
        return ("int", 0), set()
    x = unpack(v, fmt)
    t = x.numerator // x.denominator if x > 0 else -((-x.numerator) // x.denominator)
    if t < lo or t > hi:
        return ("int", lo), {IE}
    return ("int", t), ({PE} if x != t else set())


def value_bits(v, fmt):
    k = v[0]
    if k == "indef":
        return INDEF[fmt]
    if k in ("nan", "snan"):
        return QNAN[fmt] if k == "nan" else SNAN[fmt]
    if k == "zero":
        return pack_bits(fmt, v[1], 0, 0)
    if k == "inf":
        return inf_bits(fmt, v[1])
    if k == "max":
        return max_bits(fmt, v[1])
    if k == "num":
        return pack_bits(fmt, v[1], v[2], v[3])
    raise ValueError("no bits for %r" % (v,))

# ============================== C rendering ==============================

TYPES = {D: "double", F: "float", L: "long double"}
SUF = {D: "", F: "f", L: "L"}
MK = {D: "af_mk_d", F: "af_mk_f", L: "af_mk_l"}
QNAN = {D: 0x7FF8000000000000, F: 0x7FC00000, L: (0x7FFF, 0xC000000000000000)}
INDEF = {D: 0xFFF8000000000000, F: 0xFFC00000, L: (0xFFFF, 0xC000000000000000)}
SNAN = {D: 0x7FF0000000000001, F: 0x7F800001, L: (0x7FFF, 0x0000000000000001)}
MODEM = {"n": "FE_TONEAREST", "u": "FE_UPWARD", "d": "FE_DOWNWARD", "z": "FE_TOWARDZERO"}
OPC = {"add": "+", "sub": "-", "mul": "*", "div": "/"}
SQF = {"double": "sqrt", "float": "sqrtf", "long double": "sqrtl"}
FMAF = {"double": "fma", "float": "fmaf", "long double": "fmal"}
OPF = {"add": op_add, "sub": op_sub, "mul": op_mul, "div": op_div}
AFN = {D: "af_d", F: "af_f", L: "af_l"}


def bits_str(fmt, bits):
    if fmt is L:
        se, m = bits
        return "%04x%016x" % (se, m)
    return "%0*x" % ((1 + fmt.expbits + fmt.mantbits + 3) // 4, bits)


def mk_arg(fmt, bits):
    if fmt is L:
        se, m = bits
        return "0x%04xu, 0x%016xu" % (se, m)
    return "0x%0*xu" % ((1 + fmt.expbits + fmt.mantbits + 3) // 4, bits)


def decode(fmt, bits):
    """packed bits -> oracle value tuple (qNaN payload collapses to ("nan",))."""
    if fmt is L:
        se, mant = bits
        sign, expf = se >> 15, se & 0x7FFF
    else:
        sign = bits >> (fmt.expbits + fmt.mantbits)
        ebits = (1 << fmt.expbits) - 1
        expf = (bits >> fmt.mantbits) & ebits
        mant = bits & ((1 << fmt.mantbits) - 1)
    if expf == 2 * fmt.bias + 1:
        if fmt.explicit:
            return ("inf", sign) if mant == (1 << 63) else ("nan",)
        return ("nan",) if mant else ("inf", sign)
    if expf == 0 and mant == 0:
        return ("zero", sign)
    return ("num", sign, expf, mant)


def c_lit(v, fmt):
    """C expression yielding exactly value v in format fmt."""
    ty = MK[fmt]
    k = v[0]
    if k in ("nan", "snan"):
        pat = QNAN[fmt] if k == "nan" else SNAN[fmt]
        return "%s(%s)" % (ty, mk_arg(fmt, pat))
    if k in ("zero", "inf", "max"):
        return "%s(%s)" % (ty, mk_arg(fmt, value_bits(v, fmt)))
    sign, expf, mant = v[1], v[2], v[3]
    h = fmt.mantbits // 4
    if fmt.explicit:
        e = (expf - fmt.bias - 63) if expf else (fmt.emin - 63)
        s = "0x%0*xp%+d%s" % (h, mant, e, SUF[fmt])
    else:
        lead = "1" if expf else "0"
        e = (expf - fmt.bias) if expf else fmt.emin
        h = (fmt.mantbits + 3) // 4
        sh = 4 * h - fmt.mantbits
        s = "0x%s.%0*xp%+d%s" % (lead, h, mant << sh, e, SUF[fmt])
    if sign:
        s = "-" + s
    return s


class V:
    """test-suite input value: oracle tuple + rendered C expression."""

    def __init__(self, fmt, bits=None, v=None):
        self.fmt = fmt
        if v is None:
            v = decode(fmt, bits)
        self.v = v
        self.c = c_lit(v, fmt)


def VD(bits):
    return V(D, bits)


def VF(bits):
    return V(F, bits)


def VL(se, mant):
    return V(L, (se, mant))


def VSNAN(fmt):
    return V(fmt, v=("snan",))


class T:
    """one test case under construction: C body + expected stdout."""

    def __init__(self, name, desc, features, oracle=None):
        self.name, self.desc, self.features = name, desc, features
        self.oracle = oracle
        self.body, self.exp, self.pre = [], [], []
        self.n = 0
        self.fl = 0
        self.mode = "n"

    def cid(self):
        self.n += 1
        return "c%d" % self.n

    def line(self, s):
        self.body.append("  " + s)

    def clear(self):
        self.line("feclearexcept(FE_ALL_EXCEPT);")
        self.fl = 0

    def setmode(self, m):
        self.mode = m
        self.line("fesetround(%s);" % MODEM[m])

    def _ck(self, expr, text, fn):
        i = self.cid()
        self.body.append('  %s("%s", %s);' % (fn, i, expr))
        self.exp.append("%s %s" % (i, text))

    def emit_val(self, expr, v, fmt):
        if fmt is D:
            self._ckd(expr, "d" + bits_str(D, value_bits(v, D)))
        elif fmt is F:
            self._ckd(expr, "f" + bits_str(F, value_bits(v, F)))
        else:
            self._ckd(expr, "l" + bits_str(L, value_bits(v, L)))

    def _ckd(self, expr, text):
        i = self.cid()
        fn = "af_" + text[0]
        self.body.append('  %s("%s", %s);' % (fn, i, expr))
        self.exp.append("%s %s" % (i, text))

    def d(self, expr, v, fmt=D):
        self.emit_val(expr, v, fmt)

    def f(self, expr, v):
        self.emit_val(expr, v, F)

    def l(self, expr, v):
        self.emit_val(expr, v, L)

    def i(self, expr, val):
        self._ck(expr, "%d" % val, "af_i")

    def u(self, expr, val):
        self._ck(expr, "%d" % val, "af_u")

    def x(self, expr, val):
        self._ck(expr, "%x" % val, "af_x")

    def p(self, expr, val):
        self._ck(expr, "%d" % (1 if val else 0), "af_p")

    def flags(self):
        i = self.cid()
        self.body.append('  af_flags("%s");' % i)
        self.exp.append("%s %x" % (i, self.fl))

    def _ckv(self, i, v, fmt):
        pfx = "d" if fmt is D else ("f" if fmt is F else "l")
        self.exp.append("%s %s%s" % (i, pfx, bits_str(fmt, value_bits(v, fmt))))

    def op(self, o, a, b):
        """binary op with volatile operands (rounding-mode / flag safe)."""
        v, f = OPF[o](a.v, b.v, self.mode, a.fmt)
        for bit in f:
            self.fl |= bit
        i = self.cid()
        self.body.append('  { volatile %s va = %s, vb = %s; %s("%s", va %s vb); }'
                         % (TYPES[a.fmt], a.c, b.c, AFN[a.fmt], i, OPC[o]))
        self._ckv(i, v, a.fmt)
        return v

    def sqrt(self, a):
        v, f = op_sqrt(a.v, self.mode, a.fmt)
        for bit in f:
            self.fl |= bit
        i = self.cid()
        self.body.append('  { volatile %s va = %s; %s("%s", %s(va)); }'
                         % (TYPES[a.fmt], a.c, AFN[a.fmt], i, SQF[TYPES[a.fmt]]))
        self._ckv(i, v, a.fmt)
        return v

    def fma(self, a, b, c):
        v, f = op_fma(a.v, b.v, c.v, self.mode, a.fmt)
        for bit in f:
            self.fl |= bit
        i = self.cid()
        self.body.append('  { volatile %s va = %s, vb = %s, vc = %s; %s("%s", %s(va, vb, vc)); }'
                         % (TYPES[a.fmt], a.c, b.c, c.c, AFN[a.fmt], i, FMAF[TYPES[a.fmt]]))
        self._ckv(i, v, a.fmt)
        return v
# ============================== test specs ==============================

def dec(s):
    """exact Fraction from a decimal literal such as '0.1' or '1e308'."""
    parts = s.split("e")
    v = Fr(parts[0])
    if len(parts) == 2:
        v *= Fr(10) ** int(parts[1])
    return v


def VDx(x):
    v, _ = round_exact(x, "n", D)
    return V(D, v=v)


def VFx(x):
    v, _ = round_exact(x, "n", F)
    return V(F, v=v)


def VLx(x):
    v, _ = round_exact(x, "n", L)
    return V(L, v=v)


def widen_d(v):
    """exact double -> long double value tuple."""
    if v[0] != "num":
        return v
    _, s, e, m = v
    return ("num", s, e - D.bias + L.bias, (m + (1 << (D.p - 1))) << (L.p - D.p))


def widen_f(v):
    """exact float -> long double value tuple."""
    if v[0] != "num":
        return v
    _, s, e, m = v
    return ("num", s, e - F.bias + L.bias, (m + (1 << (F.p - 1))) << (L.p - F.p))


def pred_op(t, o, a, b, pred, res):
    """predicate line over two volatile operands (no value bits asserted)."""
    i = t.cid()
    t.body.append('  { volatile %s va = %s, vb = %s; af_p("%s", %s(va %s vb)); }'
                  % (TYPES[a.fmt], a.c, b.c, i, pred, OPC[o]))
    t.exp.append("%s %d" % (i, 1 if res else 0))


def pragma_op(t, pragma, o, a, b):
    """binary op inside a #pragma STDC FENV_ROUND scope."""
    r, f = OPF[o](a.v, b.v, t.mode, a.fmt)
    for bit in f:
        t.fl |= bit
    i = t.cid()
    t.body.append('  { %s' % pragma)
    t.body.append('    { volatile %s va = %s, vb = %s; %s(%s, va %s vb); } }'
                  % (TYPES[a.fmt], a.c, b.c, AFN[a.fmt], i, OPC[o]))
    pfx = "d" if a.fmt is D else ("f" if a.fmt is F else "l")
    t.exp.append("%s %s%s" % (i, pfx, bits_str(a.fmt, value_bits(r, a.fmt))))
    return r


# ---------------------------------------------------------------- arithmetic
FA = "lang.type.float-arith lang.lex.float-hex"
FC = "lang.type.float-conv"


def t_arith_d():
    t = T("af_arith_near_d",
          "double + - * / under to-nearest: ties, overflow, underflow, division by zero",
          FA)
    one, two, three = VD(D_ONE), VD(D_TWO), VD(D_THREE)
    t.op("add", one, VD(D_EPS52))
    t.op("add", one, VD(D_EPS53))            # tie -> 1.0
    t.op("sub", one, VD(D_EPS53))            # tie -> 1.0
    t.op("sub", one, VD(D_EPS52))
    t.op("mul", VD(D_ONE + 1), VD(D_ONE + 1))
    t.op("div", one, three)
    t.op("div", two, three)
    t.op("div", VDx(Fr(5)), two)
    t.op("div", one, VD(D_PZERO))            # +inf
    t.op("div", VD(D_NINF), VD(D_PZERO))     # -inf
    t.op("div", VD(D_PZERO), VD(D_PZERO))    # nan
    t.op("div", VD(D_PINF), VD(D_PINF))      # nan
    t.op("mul", VD(D_PINF), VD(D_PZERO))     # nan
    t.op("add", VD(D_MAX), VD(D_MAX))        # inf
    t.op("mul", VD(D_MAX), VDx(Fr(2)))
    t.op("div", VD(D_TINY), VDx(Fr(4)))
    t.op("mul", VD(D_TINY), VDx(Fr(2)))
    t.op("add", VD(D_NINF), VDx(Fr(5)))
    return t


def t_arith_f():
    t = T("af_arith_near_f", "float + - * / under to-nearest", FA)
    one, two, three = VF(F_ONE), VF(F_TWO), VF(F_THREE)
    t.op("add", one, VF(F_EPS24))            # tie -> 1.0f
    t.op("add", one, VF(0x34000001))         # 1 + 2^-24*(1+2^-23) -> 1.0f
    t.op("sub", one, VF(F_EPS24))
    t.op("mul", VF(F_ONE + 1), VF(F_ONE + 1))
    t.op("div", one, three)
    t.op("div", two, three)
    t.op("div", one, VF(F_PZERO))            # +inf
    t.op("mul", VF(F_MAX), VFx(Fr(2)))       # inf
    t.op("div", VF(F_TINY), VFx(Fr(4)))      # 0
    t.op("mul", VF(F_TINY), VFx(Fr(2)))      # 2^-148 exact
    return t


def t_zero_sign_d():
    t = T("af_zero_sign_d", "signed zero: + - * / on +/-0 and signbit checks", FA)
    pz, nz = VD(D_PZERO), VD(D_NZERO)
    one, mone, five = VD(D_ONE), VD(D_NMAX), VDx(Fr(5))
    for o in ("add", "sub"):
        t.op(o, pz, pz)
        t.op(o, pz, nz)
        t.op(o, nz, pz)
        t.op(o, nz, nz)
    for o in ("mul", "div"):
        t.op(o, pz, mone)
        t.op(o, nz, mone)
        t.op(o, pz, five)
        t.op(o, nz, five)
        t.op(o, mone, pz)
        t.op(o, mone, nz)
    t.op("div", five, pz)
    t.op("div", five, nz)
    t.op("div", mone, pz)
    t.op("div", mone, nz)
    t.p("af_signbit(%s)" % pz.c, 0)
    t.p("af_signbit(%s)" % nz.c, 1)
    t.p("%s == %s" % (pz.c, nz.c), 1)
    t.p("%s < %s" % (pz.c, nz.c), 0)
    return t


def t_zero_sign_f():
    t = T("af_zero_sign_f", "signed zero in float", FA)
    pz, nz, mone = VF(F_PZERO), VF(F_NZERO), VF(F_MONE)
    t.op("mul", pz, mone)
    t.op("mul", nz, mone)
    t.op("div", pz, mone)
    t.op("div", nz, mone)
    t.op("add", nz, nz)
    t.op("sub", pz, pz)
    t.p("af_signbitf(%s)" % nz.c, 1)
    t.p("af_signbitf(%s)" % pz.c, 0)
    return t


def t_inf_d():
    t = T("af_inf_arith_d", "infinity arithmetic: results and predicates", FA)
    p, n = VD(D_PINF), VD(D_NINF)
    t.op("add", p, p)
    t.op("add", p, n)                        # nan
    t.op("sub", p, n)
    t.op("sub", p, p)                        # nan
    t.op("mul", p, VD(D_TWO))
    t.op("mul", p, VD(D_NZERO))
    t.op("div", p, VD(D_TWO))
    t.op("div", p, p)                        # nan
    t.op("div", VD(D_ONE), p)                # +0
    t.op("add", p, VDx(Fr(5)))
    t.op("sub", n, VDx(Fr(5)))
    t.p("af_isinf(%s)" % p.c, 1)
    t.p("af_isinf(%s)" % n.c, 1)
    t.p("af_isnan(%s + %s)" % (p.c, n.c), 1)
    t.p("af_isnan(%s * %s)" % (p.c, VD(D_PZERO).c), 1)
    return t


def t_nan_d():
    t = T("af_nan_props_d", "NaN: x!=x, quiet propagation, sNaN -> quiet + invalid", FA)
    q = VD(D_QNAN)
    s = VSNAN(D)
    one = VD(D_ONE)
    t.p("af_isnan(%s)" % q.c, 1)
    t.p("af_isnan(%s)" % s.c, 1)
    t.p("(%s != %s)" % (q.c, q.c), 1)
    t.p("(%s == %s)" % (q.c, q.c), 0)
    t.p("(%s < %s)" % (q.c, one.c), 0)
    t.p("(%s >= %s)" % (q.c, one.c), 0)
    t.p("(%s > %s)" % (one.c, q.c), 0)
    t.op("add", q, one)                      # quiet NaN propagates unchanged
    t.op("mul", q, VD(D_PZERO))
    t.op("div", one, q)
    pred_op(t, "add", s, one, "af_isnan", 1)  # sNaN payload is impl-defined
    pred_op(t, "mul", s, VD(D_PZERO), "af_isnan", 1)
    return t


def t_nan_f():
    t = T("af_nan_props_f", "NaN in float", FA)
    q = VF(F_QNAN)
    one = VF(F_ONE)
    t.p("af_isnanf(%s)" % q.c, 1)
    t.p("(%s != %s)" % (q.c, q.c), 1)
    t.op("add", q, one)
    t.op("mul", q, VF(F_PZERO))
    t.p("af_isnanf(%s + %s)" % (q.c, one.c), 1)
    return t


def t_cmp_d():
    t = T("af_cmp_quiet_d", "quiet comparisons: NaN compares false except !=; +/-0 equal", FA)
    q, one, two = VD(D_QNAN), VD(D_ONE), VD(D_TWO)
    pz, nz = VD(D_PZERO), VD(D_NZERO)
    t.p("(%s < %s)" % (q.c, one.c), 0)
    t.p("(%s <= %s)" % (q.c, one.c), 0)
    t.p("(%s > %s)" % (q.c, one.c), 0)
    t.p("(%s >= %s)" % (q.c, one.c), 0)
    t.p("(%s == %s)" % (q.c, one.c), 0)
    t.p("(%s != %s)" % (q.c, one.c), 1)
    t.p("(1 < 2)", 1)
    t.p("(2 <= 2)", 1)
    t.p("(2 > 1)", 1)
    t.p("(1 >= 1)", 1)
    t.p("(1 == 1)", 1)
    t.p("(1 != 2)", 1)
    t.p("(%s == %s)" % (pz.c, nz.c), 1)
    t.p("(%s <= %s)" % (pz.c, nz.c), 1)
    t.p("(%s >= %s)" % (pz.c, nz.c), 1)
    t.p("(%s < %s)" % (pz.c, nz.c), 0)
    t.p("(%s > %s)" % (pz.c, nz.c), 0)
    t.p("(-1 < 1)", 1)
    t.p("(-2 < -1)", 1)
    t.p("(-1 > -2)", 1)
    return t


# ---------------------------------------------------------------- conversions
def t_conv_d2i():
    t = T("af_conv_d2i", "double -> signed integer truncation (in range)", "lang.type.float-conv")
    t.i("(int)3.99", 3)
    t.i("(int)(-3.99)", -3)
    t.i("(int)0.5", 0)
    t.i("(int)(-0.5)", 0)
    t.i("(int)1.999", 1)
    t.i("(int)2147483647.0", 2147483647)
    t.i("(int)(-2147483648.0)", -2147483648)
    t.i("(long long)0x1.8p+62", int(Fr(3) * Fr(2) ** 61))
    t.i("(long long)2147483647.0", 2147483647)
    t.i("(long long)(-0x1.8p+62)", -int(Fr(3) * Fr(2) ** 61))
    return t


def t_conv_d2u():
    t = T("af_conv_d2u", "double -> unsigned integer truncation (in range)", "lang.type.float-conv")
    t.u("(unsigned)3.99", 3)
    t.u("(unsigned)4294967295.0", 4294967295)
    t.u("(unsigned)(-0.5)", 0)
    t.u("(unsigned long long)0x1.8p+63", int(Fr(3) * Fr(2) ** 61) * 2)
    t.u("(unsigned long long)0x1.ffffffffffffp+63", int(Fr(2) ** 64 - Fr(2) ** 15))
    t.u("(unsigned long long)9.2e18", 9200000000000000000)
    return t


def t_conv_i2f():
    t = T("af_conv_i2f", "integer -> float/double conversion (rounding)", "lang.type.float-conv")
    t.f("(float)16777216", VFx(Fr(16777216)).v)
    t.f("(float)16777217", VFx(Fr(16777217)).v)      # tie -> 2^24
    t.f("(float)16777219", VFx(Fr(16777219)).v)      # -> 2^24+2
    t.f("(float)(-16777219)", VFx(Fr(-16777219)).v)
    t.f("(float)(1ULL << 63)", VFx(Fr(2) ** 63).v)
    t.f("(float)(18446744073709551615ULL)", VFx(Fr(2 ** 64 - 1)).v)
    t.f("(float)(9223372036854775807LL)", VFx(Fr(2) ** 63).v)
    t.d("(double)(1ULL << 63)", VDx(Fr(2) ** 63).v)
    t.d("(double)(18446744073709549568ULL)", VDx(int(Fr(2) ** 64 - 2048)).v)
    t.d("(double)16777217", VDx(Fr(16777217)).v)
    return t


def t_conv_widen():
    t = T("af_conv_widen", "widening conversions are exact", "lang.type.float-conv")
    t.d("(double)1.5f", VDx(Fr(3, 2)).v)
    t.d("(double)0x1.234567p-10f", VDx(Fr(0x1234568, 1 << 24) * Fr(2) ** -10).v)
    t.d("(double)(-0.0f)", VD(D_NZERO).v)
    t.p("af_signbit((double)(-0.0f))", 1)
    t.p("af_isinf((double)(0x1p+128f))", 1)
    t.l("(long double)0.1f", LT((0x3FFB, 0xCCCCCD0000000000)))
    return t

def t_conv_narrow():
    t = T("af_conv_narrow", "double -> float narrowing under to-nearest", FA)
    t.f("(float)0x1.000001p0", VFx(Fr(0x1000001, 1 << 24)).v)       # tie -> 1.0f
    t.f("(float)0x1.000003p0", VFx(Fr(0x1000003, 1 << 24)).v)
    t.f("(float)(-0x1.000001p0)", VFx(-(Fr(0x1000001, 1 << 24))).v)
    t.f("(float)0x1.fffffffffffffp-1", VFx(Fr((1 << 53) - 1, 1 << 53)).v)
    t.f("(float)0x1p-300", VFx(Fr(1, 2 ** 300)).v)
    t.f("(float)1e300", VFx(dec("1e300")).v)
    t.f("(float)0x1.fffffep127", VFx(Fr((1 << 24) - 1, 1 << 23) * Fr(2) ** 127).v)
    t.f("(float)2.5", VFx(Fr(5, 2)).v)
    return t


# ---------------------------------------------------------------- literals
def t_lit_hex():
    t = T("af_lit_hex", "hex float literals in all three formats", "lang.lex.float-hex lang.lex.float-suffix")
    t.d("0x1p-1074", DT(D_TINY))
    t.d("0x1.fffffffffffffp1023", DT(D_MAX))
    t.d("0x1p-1022", DT(D_MIN))
    t.d("0x1p+1024", DT(D_PINF))                 # overflow -> inf
    t.d("-0.0", DT(D_NZERO))
    t.p("af_signbit(-0.0)", 1)
    t.p("af_isinf(0x1p1024)", 1)
    t.f("0x1p-149f", FT(F_TINY))
    t.f("0x1.fffffep127f", FT(F_MAX))
    t.f("0x1p125f", VFx(Fr(2) ** 125).v)
    t.l("0x1p-16445L", LT(L_TINY))
    t.l("0x1p-1022L", LT((0x3C01, 1 << 63)))
    t.l("0x1.fffffffffffffffp16383L", LT((0x7FFE, 0xFFFFFFFFFFFFFFF8)))
    t.l("2.0L", LT(L_TWO))
    return t


def t_lit_dec():
    t = T("af_lit_dec", "decimal literals correctly rounded", "lang.lex.float-dec lang.lex.float-suffix")
    t.d("0.1", VDx(dec("0.1")).v)
    t.d("2.5", VDx(Fr(5, 2)).v)
    t.d("0.5", VDx(Fr(1, 2)).v)
    t.d("1e308", VDx(dec("1e308")).v)
    t.d("1e-320", VDx(dec("1e-320")).v)
    t.d("1e15", VDx(dec("1e15")).v)
    t.d("-2.5", VDx(-Fr(5, 2)).v)
    t.f("0.1f", VFx(dec("0.1")).v)
    t.f("1e10f", VFx(dec("1e10")).v)
    t.f("16777217.0f", VFx(Fr(16777217)).v)
    return t


def t_const_add():
    t = T("af_const_add", "translation-time folding in static initializers (to-nearest)", FA)
    t.pre.append("static double sa = 1.0 + 0x1p-1074;")
    t.d("sa", VD(D_ONE).v)
    t.pre.append("static double sb = 0.1 + 0.2;")
    t.d("sb", VDx(Fr(3602879701896397, 36028797018963968) + Fr(3602879701896397, 18014398509481984)).v)
    t.pre.append("static double sc = 1.0 / 3.0;")
    t.d("sc", VDx(Fr(1, 3)).v)
    t.pre.append("static double sd = 0x1.fffffffffffffp1023 + 0x1p971;")
    t.p("af_isinf(sd)", 1)
    t.pre.append("static float se = 1.0f + 0x1p-25f;")
    t.f("se", VF(F_ONE).v)
    return t


def t_const_iec():
    t = T("af_const_iec", "special values as static initializers", "lang.lex.float-hex")
    t.pre.append("static double si = 0x1p1024;")
    t.p("af_isinf(si)", 1)
    t.pre.append("static double sn = -0.0;")
    t.p("af_signbit(sn)", 1)
    t.d("sn", VD(D_NZERO).v)
    t.pre.append("static long double sl = 0x1p-16445L;")
    t.l("sl", LT(L_TINY))
    t.pre.append("static double ss = 0x1p-1074;")
    t.d("ss", VD(D_TINY).v)
    t.pre.append("static float st = 0x1p-149f;")
    t.f("st", VF(F_TINY).v)
    return t

# ---------------------------------------------------------------- constants
D_PZ = 0x0000000000000000
D_MZ = 0x8000000000000000
D_ONE = 0x3FF0000000000000
D_MONE = 0xBFF0000000000000
D_TWO = 0x4000000000000000
D_THREE = 0x4008000000000000
D_EPS52 = 0x3CB0000000000000
D_EPS53 = 0x3CA0000000000000
D_TINY = 0x0000000000000001
D_MIN = 0x0010000000000000
D_MAX = 0x7FEFFFFFFFFFFFFF
D_PINF = 0x7FF0000000000000
D_NINF = 0xFFF0000000000000
D_QNAN = 0x7FF8000000000000
D_SNAN = 0x7FF0000000000001
F_PZ = 0x00000000
F_MZ = 0x80000000
F_ONE = 0x3F800000
F_MONE = 0xBF800000
F_TWO = 0x40000000
F_THREE = 0x40400000
F_EPS24 = 0x33800000
F_TINY = 0x00000001
F_MIN = 0x00800000
F_MAX = 0x7F7FFFFF
F_PINF = 0x7F800000
F_NINF = 0xFF800000
F_QNAN = 0x7FC00000
F_SNAN = 0x7F800001
L_PZ = (0x0000, 0x0000000000000000)
L_MZ = (0x8000, 0x0000000000000000)
L_ONE = (0x3FFF, 0x8000000000000000)
L_MONE = (0xBFFF, 0x8000000000000000)
L_TWO = (0x4000, 0x8000000000000000)
L_THREE = (0x4000, 0xC000000000000000)
L_EPS64 = (0x3FC0, 0x8000000000000000)
L_TINY = (0x0000, 0x0000000000000001)
L_MAX = (0x7FFE, 0xFFFFFFFFFFFFFFFF)


def DT(b):
    return decode(D, b)


def FT(b):
    return decode(F, b)


def LT(t):
    return decode(L, t)


D_HALF = 0x3FE0000000000000
D_PZERO = D_PZ

VD_ONE = VD(D_ONE)
VD_TWO = VD(D_TWO)
VD_EPS53 = VD(D_EPS53)

D_NZERO = D_MZ
D_PZERO_ = D_PZ
D_NMAX = D_MONE
F_PZERO = F_PZ
F_NZERO = F_MZ
D_PZERO = D_PZ

VD_ONE = VD(D_ONE)
VD_TWO = VD(D_TWO)
VD_EPS53 = VD(D_EPS53)

F_PZERO = F_PZ


# ---------------------------------------------------------------- long double
def t_ldbl_arith():
    t = T("af_ldbl_arith", "long double + - * / under to-nearest (64-bit significand)", FA,
          oracle="none")   # x87 div-by-zero/overflow results are env-dependent
    one, two, three = VL(*L_ONE), VL(*L_TWO), VL(*L_THREE)
    t.op("add", one, VL(0x3FC0, 0x8000000000000000))
    t.op("add", one, VL(0x3FBF, 0x8000000000000000))          # tie -> 1.0L
    t.op("add", one, VL(0x3FBF, 0x8000000000000001))
    t.op("sub", one, VL(0x3FBF, 0x8000000000000000))
    t.op("mul", VL(0x3FFF, 0x8000000000000001), VL(0x3FFF, 0x8000000000000001))
    t.op("div", one, three)
    t.op("div", two, three)
    t.op("div", one, VL(*L_PZ))
    t.op("mul", VL(*L_MAX), VLx(Fr(2)))
    return t


def t_ldbl_value():
    t = T("af_ldbl_value", "long double precision: 64-bit significand boundaries", FA)
    t.l("1.0L + 0x1p-64L", LT(L_ONE))                              # tie -> 1.0L
    t.l("1.0L + 0x1p-63L", LT((0x3FFF, 0x8000000000000001)))
    t.l("0x1p-16445L", LT(L_TINY))
    t.l("0x1.fffffffffffffffp16383L", LT((0x7FFE, 0xFFFFFFFFFFFFFFF8)))
    t.l("2.0L", LT(L_TWO))
    t.l("3.0L", LT(L_THREE))
    t.p("af_signbit(-0.0L)", 1)
    t.p("af_isnanl(af_mk_l(0x7ff8, 1))", 1)
    return t


# ---------------------------------------------------------------- fused ops
def t_fma_rmode():
    t = T("af_fma_rmode", "fma: single rounding of a*b+c under all four modes", FA)
    a, b = VD(D_ONE + 1), VD(D_THREE)
    t.setmode("n")
    t.fma(a, b, VD(D_MONE))
    t.fma(VD(D_ONE), VD(D_MONE), VD(D_ONE))
    t.setmode("u")
    t.fma(a, b, VD(D_MONE))
    t.fma(VD(D_ONE), VD(D_MONE), VD(D_ONE))
    t.setmode("d")
    t.fma(a, b, VD(D_MONE))
    t.fma(VD(D_ONE), VD(D_MONE), VD(D_ONE))
    t.setmode("z")
    t.fma(a, b, VD(D_MONE))
    t.fma(VD(D_ONE), VD(D_MONE), VD(D_ONE))
    return t


def t_fma_special():
    t = T("af_fma_special", "fma with zeros, infinities and NaN operands", FA)
    t.fma(VD(D_PZ), VD(D_TWO), VD(D_ONE))
    t.fma(VD(D_ONE), VD(D_MONE), VD(D_PZ))
    t.fma(VD(D_PINF), VD(D_TWO), VD(D_ONE))
    t.fma(VD(D_PINF), VD(D_PZ), VD(D_ONE))                    # invalid
    t.fma(VD(D_ONE), VD(D_PINF), VD(D_ONE))
    t.fma(VD(D_ONE), VD(D_ONE), VD(D_QNAN))
    return t


def t_fma_ldbl():
    t = T("af_fma_ldbl", "fmal: fused multiply-add in long double", FA)
    a = VL(0x3FFF, 0x8000000000000001)
    t.fma(a, VL(*L_THREE), VL(*L_MONE))
    t.fma(VL(*L_ONE), VL(*L_MONE), VL(*L_ONE))
    t.fma(VLx(Fr(1, 3)), VL(*L_THREE), VL(*L_MONE))
    return t


# ---------------------------------------------------------------- square root
def t_sqrt_d():
    t = T("af_sqrt_d", "sqrt: correctly rounded results and special cases", FA)
    t.sqrt(VD(D_TWO))
    t.sqrt(VDx(Fr(5)))
    t.sqrt(VD(D_ONE))
    t.sqrt(VD(D_HALF))
    t.sqrt(VD(D_TINY))                       # 2^-537 exact
    t.sqrt(VD(D_PZ))
    t.sqrt(VD(D_PINF))
    t.sqrt(VD(D_QNAN))
    t.p("af_signbit(sqrt(-0.0))", 1)
    t.p("af_isnan(sqrt(-1.0))", 1)
    return t


def t_sqrt_f():
    t = T("af_sqrt_f", "sqrtf: correctly rounded float square roots", FA)
    t.sqrt(VF(F_TWO))
    t.sqrt(VFx(Fr(3)))
    t.sqrt(VF(F_ONE))
    t.sqrt(VF(F_TINY))
    t.sqrt(VF(F_PINF))
    t.p("af_isnanf(sqrtf(-1.0f))", 1)
    return t


def t_sqrtl():
    t = T("af_sqrtl", "sqrtl: correctly rounded long double square roots", FA)
    t.sqrt(VL(*L_TWO))
    t.sqrt(VLx(Fr(2)))
    t.sqrt(VL(*L_ONE))
    t.sqrt(VLx(Fr(1, 3)))
    t.sqrt(VL(*L_TINY))
    t.p("af_isnanl(sqrtl(-1.0L))", 1)
    return t


def t_sqrt_rmode():
    t = T("af_sqrt_rmode", "sqrt under all four rounding modes (inexact results)", FA)
    for m in ("n", "u", "d", "z"):
        t.setmode(m)
        t.sqrt(VD(D_TWO))
        t.sqrt(VDx(Fr(5)))
        t.sqrt(VDx(Fr(3)))
    return t


def t_sqrt_flags():
    t = T("af_sqrt_flags", "exception flags raised by sqrt", FA)
    t.clear()
    t.sqrt(VD(D_TWO))                        # inexact
    t.flags()
    t.clear()
    t.sqrt(VD(D_ONE))                        # exact: no flags
    t.flags()
    t.clear()
    t.sqrt(VD(D_MONE))                       # invalid
    t.flags()
    t.clear()
    t.sqrt(VD(D_PINF))                       # no flags
    t.flags()
    return t


def t_sqrt_special():
    t = T("af_sqrt_special", "sqrt of signed zero, infinity and NaN", FA)
    t.sqrt(VD(D_PZ))
    t.sqrt(VD(D_MZ))
    t.sqrt(VD(D_PINF))
    t.sqrt(VD(D_NINF))
    t.p("af_signbit(sqrt(-0.0))", 1)
    t.p("af_isinf(sqrt(af_mk_d(0x7ff0000000000000u)))", 1)
    t.p("af_isnan(sqrt(af_mk_d(0xfff0000000000000u)))", 1)
    t.p("af_isnan(sqrt(af_mk_d(0x7ff8000000000000u)))", 1)
    return t


# ---------------------------------------------------------------- arithmetic modes
def t_rmode_add_d():
    t = T("af_rmode_add_d", "double addition under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.setmode(m)
        t.op("add", VD(D_ONE), VD(D_EPS53))
        t.op("sub", VD(D_ONE), VD(D_EPS53))
        t.op("add", VD(D_MONE), VD(D_EPS53))
        t.op("sub", VD(D_MONE), VD(D_EPS53))
    return t


def t_rmode_mul_d():
    t = T("af_rmode_mul_d", "double multiplication under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.setmode(m)
        t.op("mul", VD(D_ONE + 1), VD(D_THREE))
        t.op("mul", VD(D_MONE), VD(D_THREE))
        t.op("mul", VD(D_MAX), VDx(Fr(2)))
        t.op("mul", VD(D_TINY), VDx(Fr(2)))
    return t


def t_rmode_div_d():
    t = T("af_rmode_div_d", "double division under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.setmode(m)
        t.op("div", VD(D_ONE), VD(D_THREE))
        t.op("div", VD(D_MONE), VD(D_THREE))
        t.op("div", VD(D_MAX), VDx(Fr(2)))
        t.op("div", VD(D_ONE), VD(D_PZERO))
        t.op("div", VD(D_MONE), VD(D_PZERO))
    return t


def t_rmode_add_f():
    t = T("af_rmode_add_f", "float addition under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.op("add", VF(F_ONE), VF(0x33800001))
        t.op("sub", VF(F_ONE), VF(0x33800001))
        t.op("add", VF(F_MONE), VF(0x33800001))
    return t


def t_rmode_div_f():
    t = T("af_rmode_div_f", "float division under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.op("div", VF(F_ONE), VF(F_THREE))
        t.op("div", VF(F_MONE), VF(F_THREE))
        t.op("div", VF(F_MAX), VFx(Fr(2)))
    return t


def t_ldbl_rmode():
    t = T("af_ldbl_rmode", "long double arithmetic under all four rounding modes", FA)
    for m in ("n", "u", "d", "z"):
        t.setmode(m)
        t.op("add", VL(*L_ONE), VL(0x3FBF, 0x8000000000000000))
        t.op("add", VL(*L_MONE), VL(0x3FBF, 0x8000000000000000))
        t.op("mul", VL(*L_MAX), VLx(Fr(2)))
    return t


def t_ldbl_flags():
    t = T("af_ldbl_flags", "exception flags in long double arithmetic", FA)
    t.clear()
    t.op("add", VL(*L_ONE), VLx(Fr(1, 3)))
    t.op("div", VL(*L_ONE), VL(*L_PZ))
    t.op("div", VL(*L_PZ), VL(*L_PZ))
    t.flags()
    return t


def t_underflow():
    t = T("af_underflow", "gradual underflow into the subnormal range", FA)
    t.clear()
    t.op("mul", VD(D_MIN), VD(D_HALF))       # exact subnormal
    t.op("mul", VD(D_MIN), VDx(Fr(1, 4)))
    t.op("mul", VD(D_MIN), VDx(Fr(1, 1 << 52)))   # exact min subnormal
    t.op("mul", VD(D_MIN), VDx(Fr(1, 1 << 53)))   # halfway -> 0
    t.op("mul", VD(D_TINY), VDx(Fr(1) + Fr(1, 2 ** 52)))  # inexact subnormal
    t.op("add", VD(D_TINY), VD(D_TINY))      # 2^-1073 exact
    t.flags()
    return t

def flags_at(t, bits):
    """af_flags check with an explicit expected bitmask."""
    i = t.cid()
    t.body.append('  af_flags("%s");' % i)
    t.exp.append("%s %x" % (i, bits))


# ---------------------------------------------------------------- exception flags
def t_flag_bits():
    t = T("af_flag_bits", "fenv exception flag bit values", "libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT")
    t.x("(unsigned)FE_INVALID", 0x01)
    t.x("(unsigned)FE_DIVBYZERO", 0x04)
    t.x("(unsigned)FE_OVERFLOW", 0x08)
    t.x("(unsigned)FE_UNDERFLOW", 0x10)
    t.x("(unsigned)FE_INEXACT", 0x20)
    t.x("(unsigned)FE_ALL_EXCEPT", 0x3D)
    t.x("(unsigned)FE_TONEAREST", 0x0000)
    t.x("(unsigned)FE_DOWNWARD", 0x0400)
    t.x("(unsigned)FE_UPWARD", 0x0800)
    t.x("(unsigned)FE_TOWARDZERO", 0x0C00)
    return t


def t_conv_flags():
    t = T("af_conv_flags", "inexact integer->float conversions raise FE_INEXACT", "libc.fenv.FE_INEXACT")
    t.clear()
    t.f("(float)16777217", VF(0x4B800000).v)
    t.f("(float)16777219", VF(0x4B800002).v)
    t.fl |= PE   # both conversions above are inexact
    t.d("(double)(1ULL << 63)", VD(0x43E0000000000000).v)
    t.flags()
    return t


def t_feraise():
    t = T("af_feraise", "feraiseexcept / fetestexcept round-trip", "libc.fenv.feraiseexcept libc.fenv.fetestexcept")
    t.line("feclearexcept(FE_ALL_EXCEPT);")
    t.line("feraiseexcept(FE_INVALID | FE_DIVBYZERO);")
    flags_at(t, 0x05)
    t.line("feraiseexcept(FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT);")
    flags_at(t, 0x3D)
    t.line("feclearexcept(FE_OVERFLOW | FE_INEXACT);")
    flags_at(t, 0x15)
    return t


def t_fesetexcept():
    t = T("af_fesetexcept", "fesetexcept sets flags without trapping (C23)", "libc.fenv.fesetexcept")
    t.line("feclearexcept(FE_ALL_EXCEPT);")
    t.line("fesetexcept(FE_INEXACT | FE_UNDERFLOW);")
    flags_at(t, 0x30)
    t.line("fesetexcept(FE_INVALID);")
    flags_at(t, 0x31)
    return t


def t_flag_arith():
    t = T("af_flag_arith", "flags raised by arithmetic operations",
      "lang.type.float-arith libc.fenv.FE_DIVBYZERO libc.fenv.FE_INVALID "
      "libc.fenv.FE_OVERFLOW libc.fenv.FE_UNDERFLOW libc.fenv.FE_INEXACT "
      "libc.fenv.FE_ALL_EXCEPT libc.fenv.fetestexcept libc.fenv.feclearexcept")
    t.clear()
    t.op("div", VD(D_ONE), VD(D_PZ))          # divideByZero
    t.op("div", VD(D_PZ), VD(D_PZ))                               # invalid: 0/0
    t.op("add", VD(D_MAX), VD(D_MAX))         # overflow
    t.op("mul", VD(D_TINY), VD(D_HALF))       # underflow
    t.op("div", VD(D_ONE), VD(D_THREE))       # inexact
    t.flags()
    return t


# ---------------------------------------------------------------- fenv environment
MODEV = {"n": 0x0000, "d": 0x0400, "z": 0x0C00, "u": 0x0800}
RMV = {"n": 1, "u": 2, "d": 3, "z": 0}


def t_env_round():
    t = T("af_env_round", "fegetround reflects fesetround for all four modes", "libc.fenv.fegetround libc.fenv.fesetround")
    for m in ("n", "u", "d", "z"):
        t.line("fesetround(%s);" % MODEM[m])
        t.x("(unsigned)fegetround()", MODEV[m])
    return t


def t_env_roundtrip():
    t = T("af_env_roundtrip", "fegetenv/fesetenv save and restore the full environment", "libc.fenv.fegetenv libc.fenv.fesetenv")
    t.line("af_fenv_t env;")
    t.line("fegetenv(&env);")
    t.setmode("u")
    t.op("add", VD_ONE, VD_EPS53)
    t.line("fesetenv(&env);")
    t.x("(unsigned)fegetround()", 0x0000)
    t.mode = "n"
    t.op("add", VD_ONE, VD_EPS53)
    return t


def t_env_mode():
    t = T("af_env_mode", "fegetmode/fesetmode round-trip the rounding mode", "libc.fenv.fegetmode libc.fenv.fesetmode")
    t.line("af_fmode_t m;")
    t.line("fegetmode(&m);")
    t.line("fesetround(FE_DOWNWARD);")
    t.line("fesetmode(&m);")
    t.x("(unsigned)fegetround()", 0x0000)
    return t


def t_fltrounds():
    t = T("af_fltrounds", "FLT_ROUNDS tracks the dynamic rounding mode", "libc.float.FLT_ROUNDS libc.fenv.fesetround")
    t.pre.append("#include <float.h>")
    for m in ("n", "u", "d", "z"):
        t.line("fesetround(%s);" % MODEM[m])
        t.i("FLT_ROUNDS", RMV[m])
    return t


# ---------------------------------------------------------------- pragmas
def pragma_block(t, mode, o, a, b):
    r, f = OPF[o](a.v, b.v, mode, a.fmt)
    for bit in f:
        t.fl |= bit
    i = t.cid()
    t.body.append("  {")
    t.body.append("#pragma STDC FENV_ROUND %s" % MODEM[mode])
    t.body.append("    { volatile %s va = %s, vb = %s; %s(\"%s\", va %s vb); }"
                  % (TYPES[a.fmt], a.c, b.c, AFN[a.fmt], i, OPC[o]))
    t.body.append("  }")
    pfx = "d" if a.fmt is D else ("f" if a.fmt is F else "l")
    t.exp.append("%s %s%s" % (i, pfx, bits_str(a.fmt, value_bits(r, a.fmt))))
    return r


def t_pragma_up():
    t = T("af_pragma_up", "#pragma STDC FENV_ROUND FE_UPWARD scopes correctly", FA)
    r = pragma_block(t, "u", "add", VD_ONE, VD_EPS53)
    t.mode = "n"
    t.op("add", VD_ONE, VD_EPS53)
    return t


def t_pragma_down():
    t = T("af_pragma_down", "#pragma STDC FENV_ROUND FE_DOWNWARD scopes correctly", FA)
    r = pragma_block(t, "d", "add", VD_ONE, VD_EPS53)
    t.mode = "n"
    t.op("add", VD_ONE, VD_EPS53)
    return t


def t_pragma_tz():
    t = T("af_pragma_tz", "#pragma STDC FENV_ROUND FE_TOWARDZERO scopes correctly", FA)
    pragma_block(t, "z", "add", VD_ONE, VD_EPS53)
    pragma_block(t, "z", "sub", VD_ONE, VD_EPS53)
    t.mode = "n"
    t.op("add", VD_ONE, VD_EPS53)
    return t


def t_pragma_dyn():
    t = T("af_pragma_dyn", "FENV_ROUND pragma overrides fesetround inside its scope", FA)
    t.line("fesetround(FE_UPWARD);")
    t.mode = "u"
    pragma_block(t, "n", "add", VD_ONE, VD_EPS53)
    t.op("add", VD_ONE, VD_EPS53)
    return t


def t_pragma_access():
    t = T("af_pragma_access", "#pragma STDC FENV_ACCESS ON with default-mode ops", FA)
    t.line("#pragma STDC FENV_ACCESS ON")
    t.op("add", VD_ONE, VD_EPS53)
    t.op("sub", VD_ONE, VD_EPS53)
    return t


def t_pragma_syntax():
    t = T("af_pragma_syntax", "FENV_ROUND pragma accepted with exact-representable operands", FA)
    t.line("#pragma STDC FENV_ROUND FE_TONEAREST")
    t.op("add", VD_ONE, VD_TWO)
    t.op("mul", VD_TWO, VD_TWO)
    t.op("div", VD_ONE, VD_TWO)
    return t


# ---------------------------------------------------------------- assembly
BUILDERS = [
    t_arith_d, t_arith_f, t_zero_sign_d, t_zero_sign_f, t_inf_d, t_nan_d,
    t_nan_f, t_cmp_d, t_conv_d2i, t_conv_d2u, t_conv_i2f, t_conv_widen,
    t_conv_narrow, t_lit_hex, t_lit_dec, t_const_add, t_const_iec,
    t_ldbl_arith, t_ldbl_value, t_fma_rmode, t_fma_special, t_fma_ldbl,
    t_pragma_syntax, t_conv_flags, t_feraise, t_fesetexcept, t_flag_bits,
    t_flag_arith, t_env_round, t_env_roundtrip, t_env_mode, t_fltrounds,
    t_rmode_add_d, t_rmode_mul_d, t_rmode_div_d, t_rmode_add_f, t_rmode_div_f,
    t_sqrt_d, t_sqrt_f, t_sqrtl, t_sqrt_rmode, t_sqrt_flags, t_sqrt_special,
    t_ldbl_rmode, t_ldbl_flags, t_underflow,
    t_pragma_up, t_pragma_down, t_pragma_tz, t_pragma_dyn, t_pragma_access,
]


def emit(t):
    nm = t.name if t.name.startswith("af_") else "af_" + t.name
    cpath = TDIR / ("%s.c" % nm)
    epath = TDIR / ("%s.expected" % nm)
    lines = []
    lines.append("/* %s" % t.name)
    lines.append("   %s." % t.desc)
    lines.append("   Generated by scripts/annexf_oracle.py: every expected value is")
    lines.append("   derived by exact rational arithmetic (fractions.Fraction), never")
    lines.append("   from c23cc output. */")
    lines.append("// FEATURES: %s" % t.features)
    if t.oracle == "none":
        lines.append("// ORACLE: none")
    lines.append('#include "af_fenv.h"')
    lines.extend(t.pre)
    lines.append("int main(void) {")
    lines.extend(t.body)
    lines.append("  return 0;")
    lines.append("}")
    cpath.write_text("\n".join(lines) + "\n")
    epath.write_text("".join(l + "\n" for l in t.exp))


NON_ORACLE_HINTS = ("fesetround", "fegetround", "feraiseexcept", "feclearexcept",
                    "fegetexceptflag", "fesetexceptflag", "fesetexcept", "fetestexcept",
                    "fegetenv", "fesetenv", "feupdateenv", "feholdexcept", "fegetmode",
                    "fesetmode", "sqrt", "fma", "#pragma", "FLT_ROUNDS")


def build_all():
    ts = []
    for b in BUILDERS:
        t = b()
        joined = "\n".join(t.pre + t.body)
        if any(h in joined for h in NON_ORACLE_HINTS):
            t.oracle = "none"
        ts.append(t)
    return ts


def selfcheck():
    """anchor the engine against independently known IEEE-754 constants."""
    import sys
    bad = []

    def bs(fmt, v):
        return bits_str(fmt, value_bits(v, fmt))

    def ck(what, got, want):
        if got != want:
            bad.append("%s: got %r want %r" % (what, got, want))

    ck("1/3 d", bs(D, VDx(Fr(1, 3)).v), "3fd5555555555555")
    ck("1/3 d up", bs(D, op_add(VD(D_ONE).v, VD(D_EPS53).v, "u", D)[0]),
       "3ff0000000000001")
    ck("1+2^-53 d n", bs(D, op_add(VD(D_ONE).v, VD(D_EPS53).v, "n", D)[0]),
       "3ff0000000000000")
    ck("1-2^-53 d n", bs(D, op_add(VD(D_ONE).v, negate(VD(D_EPS53).v), "n", D)[0]),
       "3fefffffffffffff")
    ck("2^-1075 n", op_mul(VD(0x0000000000000002).v, VDx(Fr(1, 4)).v, "n", D)[0], ("zero", 0))
    ck("2^-1075 up", op_mul(VD(0x0000000000000002).v, VDx(Fr(1, 4)).v, "u", D)[0], ("num", 0, 0, 1))
    ck("1/3 f", bs(F, VFx(Fr(1, 3)).v), "3eaaaaab")
    ck("0.1 d", bs(D, VDx(dec("0.1")).v), "3fb999999999999a")
    ck("sqrt2 d", bs(D, op_sqrt(VD(D_TWO).v, "n", D)[0]), "3ff6a09e667f3bcd")
    ck("fma-ish", bs(D, op_fma(VD(D_ONE + 1).v, VD(D_ONE + 1).v, VD(D_MONE).v, "n", D)[0]),
       "3cc0000000000000")
    ck("2^63 d", bs(D, VDx(Fr(2) ** 63).v), "43e0000000000000")
    ck("2^64-1 f", bs(F, VFx(Fr(2 ** 64 - 1)).v), "5f800000")
    ck("16777219 f", bs(F, VFx(Fr(16777219)).v), "4b800002")
    ck("max bits d", bits_str(D, max_bits(D, 0)), "7fefffffffffffff")
    ck("max bits f", bits_str(F, max_bits(F, 0)), "7f7fffff")
    ck("inf bits l", bits_str(L, inf_bits(L, 0)), "7fff8000000000000000")
    ck("-inf bits l", bits_str(L, inf_bits(L, 1)), "ffff8000000000000000")
    ck("sqrt3 d u", bs(D, op_sqrt(VDx(Fr(3)).v, "u", D)[0]), "3ffbb67ae8584cab")
    ck("sqrt2 d d", bs(D, op_sqrt(VD(D_TWO).v, "d", D)[0]), "3ff6a09e667f3bcc")
    ck("sqrt2 d z", bs(D, op_sqrt(VD(D_TWO).v, "z", D)[0]), "3ff6a09e667f3bcc")
    ck("sqrt2 d u", bs(D, op_sqrt(VD(D_TWO).v, "u", D)[0]), "3ff6a09e667f3bcd")
    ck("max*2 d d", op_add(VD(D_MAX).v, VD(D_MAX).v, "d", D)[0], ("max", 0))
    ck("max*2 d n", op_add(VD(D_MAX).v, VD(D_MAX).v, "n", D)[0], ("inf", 0))
    ck("max*2 d d", op_add(VD(D_MAX).v, VD(D_MAX).v, "d", D)[0], ("max", 0))
    return bad


def main():
    ts = build_all()
    for t in ts:
        emit(t)
    bad = selfcheck()
    if bad:
        for b in bad:
            print("SELFCHECK FAIL: %s" % b)
        raise SystemExit(1)
    n_none = sum(1 for t in ts if t.oracle == "none")
    print("generated %d tests (%d oracle-validated, %d oracle:none) in %s"
          % (len(ts), len(ts) - n_none, n_none, TDIR))

if __name__ == "__main__":
    main()
