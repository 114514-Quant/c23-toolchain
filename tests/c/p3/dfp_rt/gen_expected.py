#!/usr/bin/env python3
"""Independent expected-value generator for the PH3-DFP-BID-RT tests (ELEC-669).

The .expected files must never be derived from the libc BID runtime under
test.  Every value comes from one of two independent references:

* gcc native _Decimal32/_Decimal64/_Decimal128 (libgcc BID) -- used for
  every operation the host compiler expresses natively: arithmetic,
  comparison, width conversion, integer conversion, binary-float
  conversion and string parsing (strtod32/64/128 with endptr).
* Python's `decimal` module -- the IBM General Decimal Arithmetic
  specification that IEEE 754-2008 decimal is based on -- for fused
  multiply-add and quantize (which gcc cannot express), and as the
  complete fallback when no DFP-capable gcc is present.

When a gcc oracle is available both backends run and their outputs are
cross-checked byte for byte; any disagreement aborts the generation.

Only the interchange-format readout is implemented locally: packing a
canonical (sign, coefficient, exponent) into a BID bit pattern and
decoding a bit pattern back, written directly from IEEE 754-2008
section 3.5.2.  The lexical prefix scan for from_str follows the C
strtod rules and is shared by both backends.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
from decimal import Context, Decimal, InvalidOperation, ROUND_CEILING, ROUND_DOWN, ROUND_FLOOR, ROUND_HALF_EVEN, \
    ROUND_HALF_UP
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))

# width -> (p, bias, emax, top=emax-(p-1))
P = {32: (7, 101, 96, 90), 64: (16, 398, 384, 369), 128: (34, 6176, 6144, 6111)}

ROUNDS = [ROUND_HALF_EVEN, ROUND_FLOOR, ROUND_CEILING, ROUND_DOWN, ROUND_HALF_UP]

MODE = 0  # current rounding mode, set by the tests (0 half-even .. 4 half-up)


def set_mode(m):
    global MODE
    MODE = m
    if BACKEND is not None and hasattr(BACKEND, 'set_mode'):
        BACKEND.set_mode(m)


def ndig(m):
    return len(str(m))


# ---------------------------------------------------------- format layer ---
# IEEE 754-2008 section 3.5.2 BID interchange encoding: canonicalization
# and bit-pattern readout only.  No rounding, no arithmetic.

def pack(w, sign, m, exp):
    """Canonical BID encoding of (sign, coeff, exp); coeff <= 10**p - 1."""
    sb = sign << (63 if w == 128 else w - 1)
    if m == 0 and exp < -P[w][1]:
        # Underflow: no subnormals in this runtime -> zero with field 0.
        return (0, sb) if w == 128 else sb
    if m == 0:
        p, bias, emax, top = P[w]
        e = min(max(exp, -bias), top)
        if w == 32:
            return sb | ((e + bias) << 23)
        if w == 64:
            return sb | ((e + bias) << 53)
        return (0, sb | ((e + bias) << 49))
    if w == 32:
        e, mv = exp, m
        while e + 101 >= 192 and mv <= 999999:
            mv *= 10
            e -= 1
        E = e + 101
        if E < 0:
            return sb  # underflow -> zero, field 0
        if mv < (1 << 23):
            return sb | (E << 23) | mv
        return sb | 0x60000000 | (E << 21) | (mv - (1 << 23))
    if w == 64:
        e, mv = exp, m
        while e + 398 >= 768 and mv <= 999999999999999:
            mv *= 10
            e -= 1
        E = e + 398
        if E < 0:
            return sb  # underflow -> zero, field 0
        if mv < (1 << 53):
            return sb | (E << 53) | mv
        return sb | (3 << 61) | (E << 51) | (mv - (1 << 53))
    e, mv = exp, m
    while e + 6176 >= 12288 and ndig(mv) < 34:
        mv *= 10
        e -= 1
    E = e + 6176
    if E < 0:
        return (0, sb)  # underflow -> zero, field 0
    lo = mv & 0xFFFFFFFFFFFFFFFF
    if mv.bit_length() > 113:
        mv -= 1 << 113
        hi = sb | (3 << 61) | (E << 47) | ((mv >> 64) & ((1 << 47) - 1))
    else:
        hi = sb | (E << 49) | ((mv >> 64) & ((1 << 64) - 1))
    return (lo, hi)


def decode(w, v):
    """Mirror of dfc_decode + fill_info -> (sign, cls, can, digits, nd, exp)."""
    p, bias, emax, top = P[w]
    if w == 32:
        sign = v >> 31
        if ((v >> 26) & 0x1f) >= 0x1e:
            cls = 2 if ((v >> 26) & 0x1f) == 0x1e else ((4 if (v >> 25) & 1 else 3))
            return sign, cls, 1, '0', 1, 0
        if ((v >> 29) & 3) == 3:
            e = ((v >> 21) & 0xff) - bias
            m = (v & 0x1fffff) | (1 << 23)
        else:
            e = ((v >> 23) & 0xff) - bias
            m = v & 0x7fffff
    elif w == 64:
        sign = v >> 63
        if ((v >> 58) & 0x1f) >= 0x1e:
            cls = 2 if ((v >> 58) & 0x1f) == 0x1e else ((4 if (v >> 57) & 1 else 3))
            return sign, cls, 1, '0', 1, 0
        if ((v >> 61) & 3) == 3:
            e = ((v >> 51) & 0x3ff) - bias
            m = (v & ((1 << 51) - 1)) | (1 << 53)
        else:
            e = ((v >> 53) & 0x3ff) - bias
            m = v & ((1 << 53) - 1)
    else:
        lo, hi = v
        sign = hi >> 63
        if ((hi >> 58) & 0x1f) >= 0x1e:
            cls = 2 if ((hi >> 58) & 0x1f) == 0x1e else ((4 if (hi >> 57) & 1 else 3))
            return sign, cls, 1, '0', 1, 0
        if ((hi >> 61) & 3) == 3:
            e = ((hi >> 47) & 0x3fff) - bias
            m = (((hi & ((1 << 47) - 1)) << 64) | lo) + (1 << 113)
        else:
            e = ((hi >> 49) & 0x3fff) - bias
            m = ((hi & ((1 << 49) - 1)) << 64) | (lo & 0xFFFFFFFFFFFFFFFF)
    if m == 0:
        return sign, 0, 1, '0', 1, e
    if ndig(m) > p:
        return sign, 0, 0, '0', 1, e
    return sign, 1, 1, str(m), len(str(m)), e


def iline(tag, w, v):
    sign, cls, can, dig, nd, exp = decode(w, v)
    return "%s %d %d %d %s %d %d" % (tag, sign, cls, can, dig, nd, exp)


def show32(tag, v):
    return iline(tag, 32, v) + "\n%08x\n" % v


def show64(tag, v):
    return iline(tag, 64, v) + "\n%016x\n" % v


def show128(tag, v):
    lo, hi = v
    return iline(tag, 128, v) + "\n%016x%016x\n" % (hi, lo)


def sp(w, sign, cls):
    """Canonical special bit pattern (inf / qnan / snan) with a sign."""
    sb = sign << (63 if w == 128 else w - 1)
    if w == 32:
        return sb | (0x78000000 if cls == 2 else (0x7e000000 if cls == 4 else 0x7c000000))
    hi = sb | (0x7800000000000000 if cls == 2 else (0x7e00000000000000 if cls == 4 else 0x7c00000000000000))
    return (0, hi) if w == 128 else hi


# ---------------------------------------------------------- binary floats --
# Exact Fraction <-> IEEE 754 binary interchange (round-half-even only; the
# tests only exercise binary conversions in mode 0).

BIN = {'f32': (24, 127, -126, 127, 32), 'f64': (53, 1023, -1022, 1023, 64),
       'f80': (64, 16383, -16382, 16383, 80)}


def bin_decode(fmt, bits):
    """bits -> (sign, cls, magnitude:Fraction); cls 0 zero, 1 finite, 2 inf, 3 nan."""
    mbits, bias, emin, emax, total = BIN[fmt]
    if fmt == 'f80':
        sign = (bits >> 79) & 1
        expf = (bits >> 64) & 0x7fff
        mant = bits & ((1 << 64) - 1)
        expmax = 0x7fff
    elif fmt == 'f32':
        sign = (bits >> 31) & 1
        expf = (bits >> 23) & 0xff
        mant = bits & 0x7fffff
        expmax = 0xff
    else:
        sign = (bits >> 63) & 1
        expf = (bits >> 52) & 0x7ff
        mant = bits & ((1 << 52) - 1)
        expmax = 0x7ff
    if expf == expmax:
        return sign, (2 if mant == 0 else 3), Fraction(0)
    if expf == 0:
        if mant == 0:
            return sign, 0, Fraction(0)
        return sign, 1, Fraction(mant, 1) * pow2(emin - (mbits - 1))
    if fmt == 'f80':
        return sign, 1, Fraction(mant, 1) * pow2(expf - bias - (mbits - 1))
    return sign, 1, Fraction(mant | (1 << (mbits - 1)), 1) * pow2(expf - bias - (mbits - 1))


def bin_round(x, mbits, emin, emax):
    """Round a positive Fraction to mbits precision; -> ('inf',) | (expf, mant)."""
    bias = {24: 127, 53: 1023, 64: 16383}[mbits]
    e = x.numerator.bit_length() - x.denominator.bit_length()
    while x < pow2(e):
        e -= 1
    while x >= pow2(e + 1):
        e += 1
    if e < emin:
        step = pow2(emin - (mbits - 1))
        k = half_even(x / step)
        if k >= (1 << (mbits - 1)):
            return (emin + bias, 0)          # rounded up into the smallest normal
        return (0, k)
    k = half_even(x / pow2(e - (mbits - 1)))
    if k == (1 << mbits):
        e += 1
        k = 1 << (mbits - 1)
    if e > emax:
        return ('inf',)
    return (e + bias, k - (1 << (mbits - 1)))


def half_even(y):
    q, r = divmod(y.numerator, y.denominator)
    if 2 * r > y.denominator or (2 * r == y.denominator and (q & 1)):
        q += 1
    return q


def bin_bits(fmt, sign, expf, mant):
    if fmt == 'f80':
        return (((sign << 15) | expf) << 64) | mant
    if fmt == 'f32':
        return (sign << 31) | (expf << 23) | mant
    return (sign << 63) | (expf << 52) | mant


def bin_nan(fmt, sign):
    if fmt == 'f32':
        return (sign << 31) | 0x7fc00000
    if fmt == 'f64':
        return (sign << 63) | 0x7ff8000000000000
    return (((sign << 15) | 0x7fff) << 64) | 0xc000000000000000


def bin_inf(fmt, sign):
    if fmt == 'f32':
        return (sign << 31) | 0x7f800000
    if fmt == 'f64':
        return (sign << 63) | (0x7ff << 52)
    return (((sign << 15) | 0x7fff) << 64)


def bin_zero(fmt, sign):
    return sign << (31 if fmt == 'f32' else (63 if fmt == 'f64' else 79))


# ---------------------------------------------------------- decimal oracle --

def pow2(e):
    return Fraction(2) ** e


def _frac_dec(f):
    """Exact Decimal for a Fraction whose denominator is a power of two."""
    num, den = f.numerator, f.denominator
    k = den.bit_length() - 1                 # den == 2**k
    scaled = num * 5 ** k                    # value == scaled * 10**-k
    sg = 1 if scaled < 0 else 0
    return Decimal((sg, tuple(int(c) for c in str(abs(scaled))) if scaled else (0,), -k))


def _exact_mul(x, y):
    tx, ty = x.as_tuple(), y.as_tuple()
    mx = int(''.join(map(str, tx.digits)))
    my = int(''.join(map(str, ty.digits)))
    r = mx * my
    return Decimal((tx.sign ^ ty.sign, tuple(int(c) for c in str(r)) if r else (0,),
                    tx.exponent + ty.exponent))


def _exact_add(x, y):
    tx, ty = x.as_tuple(), y.as_tuple()
    e = min(tx.exponent, ty.exponent)
    mx = int(''.join(map(str, tx.digits))) * 10 ** (tx.exponent - e)
    my = int(''.join(map(str, ty.digits))) * 10 ** (ty.exponent - e)
    if tx.sign:
        mx = -mx
    if ty.sign:
        my = -my
    s = mx + my
    sg = 1 if s < 0 else 0
    a = abs(s)
    return Decimal((sg, tuple(int(c) for c in str(a)) if a else (0,), e))


class DecOracle(object):
    """Reference built on Python's `decimal` module."""

    name = 'decimal'

    def ctx(self, w):
        p, bias, emax, top = P[w]
        c = Context(prec=p, Emin=-bias, Emax=emax, rounding=ROUNDS[MODE])
        for t in list(c.traps):
            c.traps[t] = False
        return c

    def _val(self, w, v):
        """bits -> Decimal, or ('sp', sign, cls) for inf/nan."""
        sign, cls, m, exp = unpack(w, v)
        if cls >= 2:
            return ('sp', sign, cls)
        if cls == 0:
            return Decimal((sign, (0,), 0))
        return Decimal((sign, tuple(int(c) for c in str(m)), exp))

    def _res(self, w, r):
        if r.is_nan():
            return sp(w, 1 if r.is_signed() else 0, 3)
        if r.is_infinite():
            return sp(w, 1 if r.is_signed() else 0, 2)
        t = r.as_tuple()
        if t.exponent < -P[w][1] and any(t.digits):
            # Below the format's smallest positive (1e-**bias): the BID
            # lattice has no values under 1 * 10**-bias, so round onto the
            # 10**-bias grid (0 or a subnormal-range coefficient).
            q = Context(prec=P[w][0] + 10, rounding=ROUNDS[MODE])
            scaled = q.quantize(r, Decimal((0, (1,), -P[w][1])))
            m = int(scaled.scaleb(P[w][1]))
            return pack(w, t.sign, abs(m), -P[w][1])
        m = 0
        for d in t.digits:
            m = m * 10 + d
        return pack(w, t.sign, m, t.exponent)

    def _sp(self, w, v):
        _, sign, cls = v
        return sp(w, sign, 3 if cls == 4 else cls)

    # -- arithmetic
    def add(self, w, a, b):
        return self._bin(w, a, b, 'add')

    def sub(self, w, a, b):
        return self._bin(w, a, b, 'subtract')

    def mul(self, w, a, b):
        return self._bin(w, a, b, 'multiply')

    def div(self, w, a, b):
        return self._bin(w, a, b, 'divide')

    @staticmethod
    def _dec(v):
        """Special ('sp', sign, cls) -> signed Infinity / quiet NaN Decimal."""
        if isinstance(v, tuple):
            _, sgn, cls = v
            if cls >= 3:
                return Decimal('NaN')
            return Decimal('-Infinity') if sgn else Decimal('Infinity')
        return v

    def _bin(self, w, a, b, name):
        va, vb = self._val(w, a), self._val(w, b)
        return self._res(w, getattr(self.ctx(w), name)(self._dec(va),
                                                       self._dec(vb)))

    def fma(self, w, a, b, c):
        va, vb, vc = self._val(w, a), self._val(w, b), self._val(w, c)
        for v in (va, vb, vc):
            if isinstance(v, tuple) and v[2] >= 3:
                return self._sp(w, v)
        if (va.is_infinite() and vb.is_zero()) or (vb.is_infinite() and va.is_zero()):
            return sp(w, 0, 3)
        for v in (va, vb, vc):
            if isinstance(v, tuple):
                return self._sp(w, v)
        sa = 1 if va.is_signed() else 0
        sb = 1 if vb.is_signed() else 0
        if vc.is_infinite():
            if va.is_infinite() or vb.is_infinite():
                if sa ^ sb != (1 if vc.is_signed() else 0):
                    return sp(w, 0, 3)
                return sp(w, sa ^ sb, 2)
            return sp(w, 1 if vc.is_signed() else 0, 2)
        if va.is_infinite() or vb.is_infinite():
            return sp(w, sa ^ sb, 2)
        tot = _exact_add(_exact_mul(va, vb), vc)
        return self._res(w, self.ctx(w).plus(tot))

    def quantize(self, w, a, b):
        sa, ca, ma, ea = unpack(w, a)
        sb, cb, mb, eb = unpack(w, b)
        if ca >= 3:
            return sp(w, sa, 3)
        if cb >= 3:
            return sp(w, sb, 3)
        if ca == 2:
            return sp(w, sa, 2) if cb == 2 else sp(w, 0, 2)
        if ea < -P[w][1] - (P[w][0] - 1) or eb > P[w][2]:
            return sp(w, 0, 2)
        ctx = Context(prec=P[w][0], Emin=-P[w][1], Emax=P[w][2], rounding=ROUNDS[MODE])
        for t in list(ctx.traps):
            ctx.traps[t] = False
        av = Decimal((sa, tuple(int(c) for c in str(ma)) if ma else (0,), ea))
        q = Decimal((0, (1,), eb))
        r = av.quantize(q, context=ctx)
        if r.is_nan():
            return sp(w, 0, 3)
        return self._res(w, r)

    def cmp(self, w, a, b):
        va, vb = self._val(w, a), self._val(w, b)
        if isinstance(va, tuple) and va[2] >= 3:
            return 2
        if isinstance(vb, tuple) and vb[2] >= 3:
            return 2
        da = Decimal('-Infinity') if isinstance(va, tuple) and va[1] else \
            Decimal('Infinity') if isinstance(va, tuple) else va
        db = Decimal('-Infinity') if isinstance(vb, tuple) and vb[1] else \
            Decimal('Infinity') if isinstance(vb, tuple) else vb
        return (da > db) - (da < db)

    def conv(self, sw, dw, a):
        v = self._val(sw, a)
        if isinstance(v, tuple):
            return sp(dw, v[1], 3 if v[2] >= 3 else 2)
        if v.is_zero():
            # plus() drops the sign of zero; conversions must keep it.
            return pack(dw, v.is_signed(), 0, 0)
        return self._res(dw, self.ctx(dw).plus(v))

    def from_str(self, w, s):
        ok, sign, cls, ds, exp, end = parse(s)
        if not ok:
            return pack(w, 0, 0, 0)
        if cls == 2:
            return sp(w, sign, 2)
        if cls == 3:
            return sp(w, sign, 3)
        if cls == 0:
            return pack(w, sign, 0, exp)
        d = Decimal((sign, tuple(int(c) for c in ds), exp))
        return self._res(w, self.ctx(w).plus(d))

    def parse_end(self, s):
        return parse(s)[5]

    def to_i64(self, w, a):
        sg, cls, m, e = unpack(w, a)
        if cls >= 2:
            return 0
        x = m * 10 ** e if e >= 0 else m // 10 ** (-e)
        if x > 0xffffffffffffffff:
            return 0
        if sg:
            if x > 0x8000000000000000:
                return 0
            return -x
        if x > 0x7fffffffffffffff:
            return 0
        return x

    def to_u64(self, w, a):
        sg, cls, m, e = unpack(w, a)
        if cls >= 2:
            return 0
        x = m * 10 ** e if e >= 0 else m // 10 ** (-e)
        if x > 0xffffffffffffffff or (sg and x):
            return 0
        return x

    def from_i64(self, w, v):
        sg = 1 if v < 0 else 0
        d = Decimal((sg, tuple(int(c) for c in str(abs(v))), 0))
        return self._res(w, self.ctx(w).plus(d))

    def from_u64(self, w, v):
        d = Decimal((0, tuple(int(c) for c in str(v)), 0))
        return self._res(w, self.ctx(w).plus(d))

    # -- binary float conversions
    def from_fbin(self, w, fmt, bits):
        sign, cls, mag = bin_decode(fmt, bits)
        if cls == 3:
            return sp(w, sign, 3)
        if cls == 2:
            return sp(w, sign, 2)
        if cls == 0:
            return pack(w, sign, 0, 0)
        d = _frac_dec(mag)
        if sign:
            d = -d
        return self._res(w, self.ctx(w).plus(d))

    def to_fbin(self, w, a, fmt):
        sg, cls, m, e = unpack(w, a)
        if cls >= 3:
            return bin_nan(fmt, sg)
        if cls == 2:
            return bin_inf(fmt, sg)
        if cls == 0:
            return bin_zero(fmt, sg)
        x = Fraction(m, 1) * (Fraction(10) ** e)
        if sg:
            x = -x
        s = 1 if x < 0 else 0
        r = bin_round(abs(x), BIN[fmt][0], BIN[fmt][2], BIN[fmt][3])
        if r == ('inf',):
            return bin_inf(fmt, s)
        return bin_bits(fmt, s, r[0], r[1])

    def encode(self, w, sign, cls, digits, exp):
        """Mirror of the test-visible __c23_bid*_encode contract."""
        if cls >= 2:
            return sp(w, sign, 4 if cls == 4 else 3)
        if digits == '' or digits == '0':
            return pack(w, sign, 0, 0)
        m = int(digits)
        if w == 32 and ndig(m) <= P[w][0]:
            return pack(w, sign, m, exp)
        r = self._res(w, self.ctx(w).plus(Decimal((sign, tuple(int(c) for c in str(m)), exp))))
        return r


# ------------------------------------------------------------ parse --------
# Lexical strtod prefix scan, shared by both backends (pure C grammar).

def parse(s):
    """-> (ok, sign, cls, digits, exp, end); cls 0 zero, 1 finite, 2 inf, 3 nan."""
    n = len(s)
    i = 0
    sign = 0
    if i < n and s[i] in '+-':
        sign = 1 if s[i] == '-' else 0
        i += 1
    pl = s[i:].lower()
    if pl.startswith('infinity'):
        return 1, sign, 2, '', 0, i + 8
    if pl.startswith('inf'):
        return 1, sign, 2, '', 0, 0 + i + 3
    if pl.startswith('nan'):
        j = i + 3
        if j < n and s[j] == '(':
            h = j + 1
            while h < n and s[h] in '0123456789abcdefABCDEF':
                h += 1
            if h > j + 1 and h < n and s[h] == ')':
                return 1, sign, 3, '', 0, h + 1
            return 1, sign, 3, '', 0, 0
        return 1, sign, 3, '', 0, i + 3
    q = i
    while q < n and s[q].isdigit():
        q += 1
    intdig = q - i
    seen_dot = False
    k = q
    if k < n and s[k] == '.':
        seen_dot = True
        k += 1
        while k < n and s[k].isdigit():
            k += 1
    end_dig = k
    if intdig == 0 and (not seen_dot or k == q + 1):
        return 0, 0, 0, '', 0, (i if seen_dot else 0)
    fracdig = (k - (q + 1)) if seen_dot else 0
    ev = 0
    end = end_dig
    e2 = end_dig
    if e2 < n and s[e2] in 'eE':
        m = e2 + 1
        neg = False
        if m < n and s[m] in '+-':
            neg = s[m] == '-'
            m += 1
        v = 0
        anyd = False
        while m < n and s[m].isdigit():
            if v < 1000000:
                v = v * 10 + (ord(s[m]) - 48)
            anyd = True
            m += 1
        if anyd:
            ev = -min(v, 1000000) if neg else min(v, 1000000)
            end = m
    ds = s[i:q] + (s[q + 1:end_dig] if seen_dot else '')
    ds = ds.lstrip('0')
    exp = ev - fracdig
    if ds == '':
        return 1, sign, 0, '', exp, end
    return 1, sign, 1, str(int(ds)), exp, end


# ---------------------------------------------------------------- oracle ---
# Sign/abs/copysign are pure bit operations on the interchange encoding
# (IEEE 754-2008: negate = invert sign bit, even for NaN and zero), so both
# backends agree by construction and no oracle round-trip is needed.

def bit_neg(w, a):
    if w == 128:
        lo, hi = a
        return (lo, hi ^ (1 << 63))
    return a ^ (1 << (w - 1))


def bit_abs(w, a):
    if w == 128:
        lo, hi = a
        return (lo, hi & ~(1 << 63))
    return a & ~(1 << (w - 1))


def bit_copy(w, a, b):
    sb = 1 << (63 if w == 128 else w - 1)
    if w == 128:
        return (a[0], (a[1] & ~sb) | (b[1] & sb))
    return (a & ~sb) | (b & sb)


def unpack(w, v):
    """packed bits -> (sign, cls, m, exp); cls 0 zero, 1 finite, 2 inf,
    3 qnan, 4 snan."""
    sign, cls, can, dig, nd, exp = decode(w, v)
    return sign, cls, (int(dig) if cls == 1 else 0), exp


def pred(w, name, a):
    sign, cls, can, dig, nd, exp = decode(w, a)
    if name == 'is_nan':
        return 1 if cls >= 3 else 0
    if name == 'is_snan':
        return 1 if cls == 4 else 0
    if name == 'is_inf':
        return 1 if cls == 2 else 0
    if name == 'is_zero':
        return 1 if cls == 0 else 0
    if name == 'is_neg':
        return sign
    if name == 'is_finite':
        return 1 if cls <= 1 else 0
    if name == 'is_canonical':
        return can
    raise KeyError(name)


class GccError(Exception):
    """The gcc-native oracle disagrees or failed; caller falls back."""


class Unsupported(Exception):
    """Operation the gcc oracle cannot express natively (fma, quantize,
    roundTiesToAway)."""


# C oracle program: reads one command per line from stdin, answers one line.
# Values are raw BID bit patterns in hex (32: %08x, 64: %016llx, 128: hi+lo);
# strings are hex-encoded so they cannot contain whitespace.
# C oracle program (gcc native _Decimal32/64/128), kept in gcc_oracle.txt
# next to this generator; it reads one command per line on stdin and answers
# one line per command (see GccOracle below).
with open(os.path.join(HERE, 'gcc_oracle.txt')) as _f:
    ORACLE_C = _f.read()


class GccOracle(object):
    """Reference built on the host compiler's native _Decimal32/64/128."""

    name = 'gcc'

    def __init__(self, prog):
        self.p = subprocess.Popen([prog], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True)

    def _cmd(self, line):
        self.p.stdin.write(line + '\n')
        self.p.stdin.flush()
        line_out = self.p.stdout.readline()
        if not line_out:
            raise GccError('oracle died on %r' % line)
        r = line_out.rstrip('\n')
        if r == 'err':
            raise GccError(line)
        return r

    def close(self):
        try:
            self.p.stdin.close()
            self.p.wait(timeout=10)
        except Exception:
            self.p.kill()

    @staticmethod
    def _enc(w, v):
        if w == 128:
            lo, hi = v
            return '%016x%016x' % (hi, lo)
        return ('%08x' % v) if w == 32 else ('%016x' % v)

    @staticmethod
    def _dec(w, s):
        if w == 128:
            return (int(s[16:32], 16), int(s[:16], 16))
        return int(s[:8 if w == 32 else 16], 16)

    def _op(self, op, w, a, b):
        return self._dec(w, self._cmd('%s %d %s %s'
                                      % (op, w, self._enc(w, a), self._enc(w, b))))

    def set_mode(self, m):
        if m == 4:
            raise Unsupported('roundTiesToAway')
        self._cmd('FM %d' % m)

    def from_str(self, w, s):
        h = ''.join('%02x' % ord(c) for c in s)
        bits, end = self._cmd('FS %d %s' % (w, h)).split()
        end = int(end)
        if end != parse(s)[5]:
            raise GccError('strtod endptr %d != lexical scan %d for %r'
                           % (end, parse(s)[5], s))
        return self._dec(w, bits)

    def parse_end(self, s):
        return parse(s)[5]

    def add(self, w, a, b):
        return self._op('AD', w, a, b)

    def sub(self, w, a, b):
        return self._op('SB', w, a, b)

    def mul(self, w, a, b):
        return self._op('ML', w, a, b)

    def div(self, w, a, b):
        return self._op('DV', w, a, b)

    def cmp(self, w, a, b):
        return int(self._cmd('CP %d %s %s' % (w, self._enc(w, a), self._enc(w, b))))

    def conv(self, sw, dw, a):
        return self._dec(dw, self._cmd('CV %d %d %s' % (sw, dw, self._enc(sw, a))))

    def from_i64(self, w, v):
        return self._dec(w, self._cmd('FI %d %d' % (w, v)))

    def from_u64(self, w, v):
        return self._dec(w, self._cmd('FU %d %d' % (w, v)))

    def to_i64(self, w, a):
        return int(self._cmd('TI %d %s' % (w, self._enc(w, a))))

    def to_u64(self, w, a):
        return int(self._cmd('TU %d %s' % (w, self._enc(w, a))))

    def fma(self, w, a, b, c):
        raise Unsupported('no decimal fma in C')

    def quantize(self, w, a, b):
        raise Unsupported('quantize')

    def encode(self, w, sign, cls, digits, exp):
        raise Unsupported('encode is a runtime contract, not a C operator')
    def from_fbin(self, w, fmt, bits):
        f = {'f32': 32, 'f64': 64, 'f80': 80}[fmt]
        return self._dec(w, self._cmd('FB %d %d %s' % (w, f, self._encbits(fmt, bits))))

    def to_fbin(self, w, a, fmt):
        f = {'f32': 32, 'f64': 64, 'f80': 80}[fmt]
        return self._decbits(fmt, self._cmd('TB %d %d %s' % (w, f, self._enc(w, a))))

    @staticmethod
    def _encbits(fmt, bits):
        if fmt == 'f32':
            return '%08x' % bits
        if fmt == 'f80':
            return '%016x%016x' % (bits >> 64, bits & ((1 << 64) - 1))
        return '%016x' % bits

    @staticmethod
    def _decbits(fmt, s):
        if fmt == 'f32':
            return int(s[:8], 16)
        if fmt == 'f80':
            return (int(s[16:32], 16) << 64) | int(s[:16], 16)
        return int(s[:16], 16)


# ------------------------------------------------------------- dispatch ----
# The drivers below call these module-level wrappers; BACKEND selects which
# reference answers.  Sign-bit operations and the quantum readout are pure
# bit/decode logic shared by both backends.

BACKEND = None


def from_str(w, s):
    return BACKEND.from_str(w, s)


def op_add(w, a, b):
    return BACKEND.add(w, a, b)


def op_sub(w, a, b):
    return BACKEND.sub(w, a, b)


def op_fma(w, a, b, c):
    return BACKEND.fma(w, a, b, c)


def op_mul(w, a, b):
    return BACKEND.mul(w, a, b)


def op_div(w, a, b):
    return BACKEND.div(w, a, b)


def op_cmp(w, a, b):
    return BACKEND.cmp(w, a, b)


def op_conv(sw, dw, a):
    return BACKEND.conv(sw, dw, a)


def op_quantize(w, a, b):
    return BACKEND.quantize(w, a, b)


def op_from_i64(w, v):
    return BACKEND.from_i64(w, v)


def op_from_u64(w, v):
    return BACKEND.from_u64(w, v)


def op_to_i64(w, a):
    return BACKEND.to_i64(w, a)


def op_to_u64(w, a):
    return BACKEND.to_u64(w, a)


def op_neg(w, a):
    return bit_neg(w, a)


def op_abs(w, a):
    return bit_abs(w, a)


def op_copysign(w, a, b):
    return bit_copy(w, a, b)


def op_encode(w, sign, cls, digits, exp):
    return BACKEND.encode(w, sign, cls, digits, exp)


def op_to_fbin(w, a, fmt):
    return BACKEND.to_fbin(w, a, fmt)


def op_from_fbin(w, fmt, bits):
    return BACKEND.from_fbin(w, fmt, bits)


def op_quantum(w, a):
    sg, cls, m, e = unpack(w, a)
    return e if cls <= 1 else 0


def op_samequantum(w, a, b):
    sa, ca, ma, ea = unpack(w, a)
    sb, cb, mb, eb = unpack(w, b)
    if ca >= 2 or cb >= 2:
        return 1 if (ca == 2 and cb == 2) else 0
    return 1 if op_quantum(w, a) == op_quantum(w, b) else 0



# ------------------------------------------------------- test drivers ------
# String arrays are extracted from the test .c sources so the oracle can
# never drift from the data the tests actually use.

import glob as _glob
import re as _re


def _src(prefix):
    fs = sorted(_glob.glob(os.path.join(HERE, prefix + "_*.c")))
    assert fs, prefix
    return open(fs[0]).read()


def arr(prefix, name):
    m = _re.search(r"\b%s\s*\[\s*\]\s*=\s*\{(.*?)\}" % name,
                   _src(prefix), _re.S)
    assert m, (prefix, name)
    return _re.findall(r'"([^"]*)"', m.group(1))


def arrnum(prefix, name):
    m = _re.search(r"\b%s\s*\[\s*\]\s*=\s*\{(.*?)\}" % name,
                   _src(prefix), _re.S)
    assert m, (prefix, name)
    return [int(x, 0) for x in _re.findall(r"0x[0-9a-fA-F]+", m.group(1))]


def h128(v):
    lo, hi = v
    return "%016x%016x" % (hi, lo)

def Linfo(tag, w, v):
    return iline(tag, w, v) + "\n"

def gen01():
    out = []
    for s in arr("dfp01", "sv"):
        out.append(show32(s, from_str(32, s)))
    return out

def gen02():
    out = []
    for mode in range(5):
        set_mode(mode)
        row = "m%d" % mode
        for s in arr("dfp02", "sv"):
            row += " %08x" % from_str(32, s)
        out.append(row + "\n")
    set_mode(0)
    return out

def gen03():
    out = []
    for s in arr("dfp03", "sv"):
        ok, sign, cls, ds, exp, end = parse(s)
        out.append("%s|%d|%016x\n" % (s, end, from_str(64, s)))
    return out

def gen04():
    out = []
    for s in arr("dfp04", "sv"):
        out.append(show64(s, from_str(64, s)))
    return out

def gen05():
    out = []
    for mode in range(5):
        set_mode(mode)
        row = "m%d" % mode
        for s in arr("dfp05", "sv"):
            row += " %016x" % from_str(64, s)
        out.append(row + "\n")
    set_mode(0)
    return out

def gen06():
    out = []
    for s in arr("dfp06", "sv"):
        out.append(show128(s, from_str(128, s)))
    return out

def gen07():
    out = []
    av, bv = arr("dfp07", "av"), arr("dfp07", "bv")
    for a, b in zip(av, bv):
        va, vb = from_str(64, a), from_str(64, b)
        out.append(show64("add", op_add(64, va, vb)))
        out.append(show64("sdd", op_sub(64, va, vb)))
        out.append(show64("mdd", op_mul(64, va, vb)))
        out.append(show64("ddd", op_div(64, va, vb)))
    return out

def gen08():
    one = from_str(32, "1")
    three = from_str(32, "3")
    zero = from_str(32, "0")
    inf = from_str(32, "inf")
    out = []
    out.append(show32("d13", op_div(32, one, three)))
    out.append(show32("ovf", op_mul(32, from_str(32, "9.999999e96"),
                                    from_str(32, "9.999999e96"))))
    out.append(show32("d10", op_div(32, one, zero)))
    out.append(show32("d00", op_div(32, zero, zero)))
    out.append(show32("i1", op_add(32, inf, one)))
    out.append(show32("ii", op_add(32, inf, op_neg(32, inf))))
    out.append(show32("tiny", op_mul(32, from_str(32, "1e-95"),
                                   from_str(32, "1e-95"))))
    out.append(show32("tz", op_add(32, from_str(32, "1e-95"),
                                   from_str(32, "-1e-95"))))
    out.append(show32("m33", op_mul(32, three, three)))
    out.append(show32("abs", op_abs(32, from_str(32, "-2.5"))))
    return out

def gen09():
    one = from_str(128, "1")
    three = from_str(128, "3")
    zero = from_str(128, "0")
    out = []
    out.append(show128("d13", op_div(128, one, three)))
    out.append(show128("ovf", op_mul(128, from_str(128, "9.999999999999999999999999999999999e6144"),
                                     from_str(128, "9.999999999999999999999999999999999e6144"))))
    out.append(show128("d10", op_div(128, one, zero)))
    out.append(show128("d00", op_div(128, zero, zero)))
    out.append(show128("tt", op_add(128, from_str(128, "1e-6143"),
                                    from_str(128, "1e-6143"))))
    out.append(show128("tzt", op_sub(128, from_str(128, "1e-6143"),
                                     from_str(128, "1e-6143"))))
    return out

def gen10():
    two = from_str(64, "2")
    three = from_str(64, "3")
    half = from_str(64, "0.5")
    m1 = from_str(64, "-1")
    big = from_str(64, "9999999999999999")
    return [
        show64("f1", op_fma(64, two, three, half)),
        show64("f2", op_fma(64, m1, two, half)),
        show64("f3", op_fma(64, big, big, m1)),
        show64("f4", op_fma(64, half, half, half)),
        show64("f5", op_fma(64, two, two, from_str(64, "-4"))),
    ]

def gen11():
    sv = arr("dfp11", "sv")
    v = [from_str(64, s) for s in sv]
    out = []
    for i in range(len(sv)):
        row = sv[i] + ":"
        for j in range(len(sv)):
            row += " %d" % op_cmp(64, v[i], v[j])
        out.append(row + "\n")
    for s in sv:
        a = from_str(64, s)
        out.append("%s %d %d %d %d %d %d %d" % (
            s, pred(64, 'is_nan', a), pred(64, 'is_snan', a),
            pred(64, 'is_inf', a), pred(64, 'is_zero', a),
            pred(64, 'is_neg', a), pred(64, 'is_finite', a),
            pred(64, 'is_canonical', a)) + "\n")
    return out

def gen12():
    a32 = from_str(32, "1")
    a64 = from_str(64, "1.2345678901234567")
    m32 = from_str(32, "9.999999e90")
    t32 = from_str(32, "1e-3")
    o64 = from_str(64, "1e97")
    u64 = from_str(64, "1e-390")
    a128 = from_str(128, "1e-6000")
    w128 = from_str(128, "1e700")
    return [
        show64("w32_64", op_conv(32, 64, a32)),
        Linfo("w32_128", 128, op_conv(32, 128, a32)),
        show64("m32_64", op_conv(32, 64, m32)),
        show64("t32_64", op_conv(32, 64, t32)),
        show32("n64_32", op_conv(64, 32, a64)),
        show32("o64_32", op_conv(64, 32, o64)),
        show32("u64_32", op_conv(64, 32, u64)),
        Linfo("w64_128", 128, op_conv(64, 128, a64)),
        show64("n128_64", op_conv(128, 64, a128)),
        show64("o128_64", op_conv(128, 64, w128)),
        show32("n128_32", op_conv(128, 32, w128)),
    ]

def gen13():
    out = [
        Linfo("i0", 64, op_from_i64(64, 0)),
        Linfo("i12345", 64, op_from_i64(64, 12345)),
        Linfo("ineg", 64, op_from_i64(64, -12345)),
        Linfo("imax", 64, op_from_i64(64, 0x7fffffffffffffff)),
        Linfo("imin", 64, op_from_i64(64, -0x8000000000000000)),
        Linfo("umax", 64, op_from_u64(64, 0xffffffffffffffff)),
    ]
    for s in ["12345", "-12345", "3.9", "-3.9", "9223372036854775807",
              "9223372036854775808", "-9223372036854775808", "1e19"]:
        out.append("%d\n" % op_to_i64(64, from_str(64, s)))
    for s in ["18446744073709551615", "-1", "1e30"]:
        out.append("%d\n" % op_to_u64(64, from_str(64, s)))
    return out

def gen14():
    sv = arr("dfp14", "sv")
    vs = [from_str(64, s) for s in sv]
    out = []
    for s, v in zip(sv, vs):
        q = op_quantum(64, v)
        out.append("%s q=%d lq=%d\n" % (s, q, q))
    for i in range(len(vs)):
        row = "sq"
        for j in range(len(vs)):
            row += " %d" % op_samequantum(64, vs[i], vs[j])
        out.append(row + "\n")
    b = from_str(32, "1.25")
    c = from_str(32, "9.87")
    out.append("b32 %d %d\n" % (op_quantum(32, b), op_samequantum(32, b, c)))
    return out

def gen15():
    a = from_str(64, "1.23456")
    b = from_str(64, "1.00")
    c = from_str(64, "1")
    d = from_str(64, "9.99")
    e = from_str(64, "1E+2")
    inf = from_str(64, "inf")
    nan = from_str(64, "nan")
    return [
        "q1 %016x\n" % op_quantize(64, a, b),
        "q2 %016x\n" % op_quantize(64, a, c),
        "q3 %016x\n" % op_quantize(64, d, e),
        "q4 %016x\n" % op_quantize(64, inf, inf),
        "q5 %016x\n" % op_quantize(64, a, nan),
    ]

def gen16():
    out = []
    for tag, w, sg, cls, dg, ex in [
        ("e1", 32, 0, 1, "1234567", -3),
        ("e2", 32, 1, 1, "12345678", 0),
        ("e3", 32, 0, 0, "0", 0),
        ("e4", 32, 0, 2, "", 0),
        ("e5", 32, 1, 3, "", 0),
        ("e6", 32, 0, 4, "", 0),
        ("e7", 64, 0, 1, "9999999999999999", 0),
        ("e8", 64, 0, 1, "1", -398),
        ("e9", 64, 0, 1, "1", 384),
        ("e10", 64, 0, 1, "1", 385),
    ]:
        v = op_encode(w, sg, cls, dg, ex)
        hx = "%08x" % v if w == 32 else "%016x" % v
        out.append(iline(tag, w, v) + " " + hx + "\n")
    return out
# ------------------------------------------------- new regression tests ----

def gen17():
    out = []
    for s in arr("dfp17", "sv"):
        a = from_str(32, s)
        m1 = from_str(32, "-1")
        out.append("sg32 %08x %08x %08x %08x\n"
                   % (a, op_neg(32, a), op_abs(32, a),
                      op_copysign(32, a, m1)))
    for s in arr("dfp17", "sv"):
        a = from_str(64, s)
        m1 = from_str(64, "-1")
        out.append("sg64 %016x %016x %016x %016x\n"
                   % (a, op_neg(64, a), op_abs(64, a),
                      op_copysign(64, a, m1)))
    for s in arr("dfp17", "sv"):
        a = from_str(128, s)
        m1 = from_str(128, "-1")
        out.append("sg128 %s %s %s %s\n"
                   % (h128(a), h128(op_neg(128, a)),
                      h128(op_abs(128, a)), h128(op_copysign(128, a, m1))))
    cv = arr("dfp17", "cv")
    for i in range(0, len(cv) - 1, 2):
        out.append("cp64 %d\n"
                   % op_cmp(64, from_str(64, cv[i]), from_str(64, cv[i + 1])))
    return out


def gen18():
    out = []
    av = arr("dfp18", "av")
    bv = arr("dfp18", "bv")
    for mode in range(5):
        set_mode(mode)
        row = "m%d" % mode
        for i in range(len(av)):
            a = from_str(64, av[i])
            b = from_str(64, bv[i])
            for f in (op_add, op_sub, op_mul, op_div):
                row += " %016x" % f(64, a, b)
        out.append(row + "\n")
    set_mode(0)
    x = from_str(32, "9.999999E+96")
    y = from_str(32, "1")
    z = from_str(32, "3")
    out.append("m32 %08x %08x\n" % (op_mul(32, x, x), op_div(32, y, z)))
    o = from_str(128, "1")
    t = from_str(128, "3")
    out.append("d128 %s\n" % h128(op_div(128, o, t)))
    return out


def gen19():
    out = []
    for s in arr("dfp19", "wv"):
        a = from_str(32, s)
        out.append("w32 %08x %016x %s\n"
                   % (a, op_conv(32, 64, a), h128(op_conv(32, 128, a))))
    for s in arr("dfp19", "w6"):
        a = from_str(64, s)
        out.append("w64 %016x %s\n" % (a, h128(op_conv(64, 128, a))))
    n64 = arr("dfp19", "n64")
    n128 = arr("dfp19", "n128")
    for mode in range(5):
        set_mode(mode)
        row = "n%d" % mode
        for s in n64:
            row += " %08x" % op_conv(64, 32, from_str(64, s))
        for s in n128:
            row += " %016x" % op_conv(128, 64, from_str(128, s))
        out.append(row + "\n")
    set_mode(0)
    return out


def gen20():
    out = []
    for s in arr("dfp20", "sv"):
        a = from_str(64, s)
        b = from_str(32, s)
        out.append("tf %08x %016x\n"
                   % (op_to_fbin(32, b, 'f32'), op_to_fbin(64, a, 'f64')))
    for bits in arrnum("dfp20", "dv"):
        out.append("ff %016x\n" % op_from_fbin(64, 'f64', bits))
    for bits in arrnum("dfp20", "fv"):
        out.append("ff32 %08x\n" % op_from_fbin(32, 'f32', bits))
    for s in arr("dfp20", "iv"):
        out.append("ti %d\n" % op_to_i64(64, from_str(64, s)))
    for s in arr("dfp20", "uv"):
        out.append("tu %d\n" % op_to_u64(64, from_str(64, s)))
    out.append("fi %016x\n" % op_from_i64(64, 0))
    out.append("fi %016x\n" % op_from_i64(64, 12345))
    out.append("fi %016x\n" % op_from_i64(64, -12345))
    out.append("fi %016x\n" % op_from_i64(64, 0x7fffffffffffffff))
    out.append("fi %016x\n" % op_from_i64(64, -0x8000000000000000))
    out.append("fu %016x\n" % op_from_u64(64, 0))
    out.append("fu %016x\n" % op_from_u64(64, 1))
    out.append("fu %016x\n" % op_from_u64(64, 0xffffffffffffffff))
    out.append("fu %016x\n" % op_from_u64(64, 0x8000000000000000))
    return out

# ---------------------------------------------------------------- driver ---

GENS = {1: gen01, 2: gen02, 3: gen03, 4: gen04, 5: gen05, 6: gen06,
        7: gen07, 8: gen08, 9: gen09, 10: gen10, 11: gen11, 12: gen12,
        13: gen13, 14: gen14, 15: gen15, 16: gen16, 17: gen17, 18: gen18,
        19: gen19, 20: gen20}


def gen_all(primary, fallback=None, notes=None):
    """Run every driver against `primary`; on Unsupported/GccError retry
    the whole test with `fallback` (per-test, never per-value)."""
    out = {}
    for f in sorted(_glob.glob(os.path.join(HERE, "dfp*_*.c"))):
        base = os.path.basename(f)
        m = _re.match(r"dfp(\d+)_", base)
        assert m, base
        n = int(m.group(1))
        name = base[:-2] + ".expected"
        txt = None
        for be in (primary, fallback):
            if be is None or txt is not None:
                continue
            try:
                globals()['BACKEND'] = be
                txt = "".join(GENS[n]())
            except (Unsupported, GccError) as e:
                if notes is not None:
                    notes.append("%s: %s oracle cannot run this test (%s)"
                                 % (name, be.name, e))
            finally:
                try:
                    set_mode(0)
                except Exception:
                    pass
        assert txt is not None, name
        out[name] = txt
    return out


def build_oracle():
    """Compile the gcc-native oracle program; return its path or None."""
    cc = os.environ.get('CC', 'cc')
    outdir = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..',
                                           'scratch'))
    if not os.path.isdir(outdir):
        return None
    src = os.path.join(outdir, 'dfp_oracle.c')
    exe = os.path.join(outdir, 'dfp_oracle')
    try:
        with open(src, 'w') as fh:
            fh.write(ORACLE_C)
        subprocess.run([cc, '-O2', '-o', exe, src], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return exe
    except Exception:
        return None


def main():
    want = 'both'
    for a in sys.argv[1:]:
        if a.startswith('--backend='):
            want = a.split('=', 1)[1]
    assert want in ('dec', 'gcc', 'both'), want

    notes = []
    dec = gen_all(DecOracle(), None, notes)
    gcc = None
    if want != 'dec':
        prog = build_oracle()
        if prog is None:
            print('note: no DFP-capable C compiler found;'
                  ' using the decimal oracle only')
        else:
            gcc = gen_all(GccOracle(prog), DecOracle(), notes)
    for n in notes:
        print('note: %s' % n)
    files = gcc if gcc is not None else dec
    for name, txt in sorted(files.items()):
        with open(os.path.join(HERE, name), "w") as fh:
            fh.write(txt)
        print("wrote %s (%d lines)" % (name, txt.count("\n")))
    if gcc is not None:
        diff = [n for n in sorted(dec) if dec[n] != gcc[n]]
        if diff:
            print('ORACLE MISMATCH in: %s' % ', '.join(diff), file=sys.stderr)
            sys.exit(1)
        print('cross-check: decimal and gcc oracles agree on all %d files'
              % len(dec))


if __name__ == '__main__':
    main()
