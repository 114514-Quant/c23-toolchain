#!/usr/bin/env python3
"""Independent oracle for the PH3-DFP-STDIO tests (ELEC-690).

Re-implements, directly from the C23 text, the decimal floating-point
formatting and parsing rules:

* 7.23.6.1  fprintf conversions with the H / D / DD length modifiers
  (a A e E f F g G), including the rule that a missing precision means
  the exact representation (the quantum) for decimal floating types;
* 7.24.1.6  strtod32/64/128 and wcstod32/64/128 (subject sequence,
  endptr, ERANGE on overflow / inexact underflow, quantum from the
  digit string, rounding per the current decimal rounding mode);
* 7.25.3.1  strfromd32/64/128.

Nothing here is derived from the libc under test: only Python's
`decimal` module and integers are used.

Value representation: a pair (digits, exp) plus a separate sign, where
digits is a string of decimal digits without leading zeros ("0" for
zero) and the value is sign * int(digits) * 10**exp.  This is the
quantum-carrying representation of a decimal floating type: trailing
zeros are significant and carry the quantum.

Rounding modes (IEEE 754-2008 / C23 fenv, as returned by
fe_dec_getround): 0 ties-to-even, 1 toward -inf, 2 toward +inf,
3 toward zero, 4 ties-away-from-zero.
"""
import re
from decimal import Decimal, localcontext, ROUND_HALF_EVEN, ROUND_FLOOR, \
    ROUND_CEILING, ROUND_DOWN, ROUND_HALF_UP

ROUNDS = [ROUND_HALF_EVEN, ROUND_FLOOR, ROUND_CEILING, ROUND_DOWN,
          ROUND_HALF_UP]

# type width -> (precision p, emin, emax).  The stored exponent range
# is [emin-(p-1), emax-(p-1)] (the -bias .. emax-(p-1) of the BID
# encoding; e.g. _Decimal32: p=7, emin=-95, emax=96, exponents
# -101..90).
TYPES = {32: (7, -95, 96), 64: (16, -383, 384), 128: (34, -6143, 6144)}


def _ci(s, lit, i):
    """case-insensitive match of lit at s[i:] -> length matched or 0"""
    if len(s) - i < len(lit):
        return 0
    for k, ch in enumerate(lit):
        if s[i + k].lower() != ch:
            return 0
    return len(lit)


def _norm(digits, exp):
    """strip leading zeros; value = int(ds) * 10**exp'"""
    ds = digits.lstrip('0')
    if not ds:
        return '0', 0
    return ds, exp + (len(digits) - len(ds))


def _round_to_p(digits, exp, p, mode):
    """round the nonzero int(digits)*10**exp to p significant digits
    -> (digit string, exp)"""
    with localcontext() as ctx:
        ctx.prec = p
        ctx.rounding = ROUNDS[mode]
        r = +Decimal((0, tuple(int(c) for c in digits), exp))
    t = r.as_tuple()
    ds = ''.join(str(x) for x in t.digits)
    if ds == '0':
        return '0', 0
    return ds, t.exponent


def quantize(ed, ee, w, mode=0, sign=0):
    """Round the exact value sign*int(ed)*10**ee into the encoding of
    type w.  Returns (cls, ds, ex, erange) with cls 0 zero, 1 finite,
    2 inf; ds is the digit string ('0' for zero, '' for inf) and ex the
    stored exponent.  The quantum exponent is floored at emin-(p-1)
    (the -bias of the encoding): values in the subnormal range keep the
    smallest quantum, and an inexact result there underflows (C23
    7.24.1.6: ERANGE on overflow and on inexact underflow; an exactly
    representable subnormal is not an error)."""
    p, emin, emax = TYPES[w]
    qmin = emin - (p - 1)
    qmax = emax - (p - 1)
    if ed == '' or ed.lstrip('0') == '':
        return 0, '0', max(qmin, min(qmax, ee)), 0
    ed, ee = _norm(ed, ee)
    adj = ee + len(ed) - 1
    e_t = max(ee, adj - (p - 1), qmin)
    if ee >= e_t:
        m = int(ed) * 10 ** (ee - e_t)
        inexact = False
    else:
        d10 = 10 ** (e_t - ee)
        m, rem = divmod(int(ed), d10)
        inexact = rem != 0
        if inexact:
            cmp_half = 1 if 2 * rem > d10 else (-1 if 2 * rem < d10 else 0)
            if mode == 0:
                inc = cmp_half > 0 or (cmp_half == 0 and (m & 1))
            elif mode == 4:
                inc = cmp_half >= 0
            elif mode == 1:
                inc = sign == 1
            elif mode == 2:
                inc = sign == 0
            else:
                inc = False
            if inc:
                m += 1
    if m == 0:
        return 0, '0', 0, 1 if inexact else 0
    ds = str(m)
    if e_t + len(ds) - 1 > emax:
        # overflow (IEEE 754-2008 4.3.3): Inf for the nearest modes and
        # for directional modes whose direction is away from the max
        # finite magnitude, else the max finite; ERANGE either way.
        if mode == 0 or mode == 4 or (mode == 1 and sign) or \
                (mode == 2 and not sign):
            return 2, '', qmax, 1
        return 1, '9' * p, qmax, 1
    return 1, ds, e_t, 0


def parse_str(s, w, mode=0, width=0):
    """C23 strtodN subject-sequence parse (decimal and hex forms).

    Returns (ok, sign, cls, digits, exp, end, erange) with cls 0 zero,
    1 finite, 2 inf, 3 nan; digits '' for specials.  end is the offset
    of the first character not consumed (0 when nothing was consumed).
    """
    lim = width if width else len(s)
    i = 0
    while i < len(s) and i < lim and s[i] in ' \t\n\v\f\r':
        i += 1
    start = i
    sign = 0
    if i < len(s) and i < lim and s[i] in '+-':
        sign = 1 if s[i] == '-' else 0
        i += 1
    for lit, cls in (('infinity', 2), ('inf', 2), ('nan', 3)):
        n = _ci(s, lit, i)
        if n:
            j = i + n
            if cls == 3 and j < len(s) and s[j] == '(':
                k = j + 1
                while k < len(s) and s[k] in '0123456789abcdefABCDEF_':
                    k += 1
                if k > j + 1 and k < len(s) and s[k] == ')':
                    return (1, sign, 3, '', 0, k + 1, 0)
                return (1, sign, 3, '', 0, j, 0)
            return (1, sign, cls, '', 0, j, 0)
    # hexadecimal form 0x h.h p exp
    if i + 1 < len(s) and i + 1 < lim and s[i] == '0' and s[i + 1] in 'xX':
        j = i + 2
        mant = ''
        while j < len(s) and j < lim and (s[j] in '0123456789abcdefABCDEF'
                                          or s[j] == '.'):
            mant += s[j]
            j += 1
        if not mant or mant == '.':
            return 0, sign, 0, '', 0, start, 0
        e = 0
        if j < len(s) and s[j] in 'pP':
            k = j + 1
            eneg = False
            if k < len(s) and s[k] in '+-':
                eneg = s[k] == '-'
                k += 1
            d = ''
            while k < len(s) and k < lim and s[k].isdigit():
                d += s[k]
                k += 1
            if d:
                e = min(int(d), 10 ** 6)
                e = -e if eneg else e
                j = k
        dot = mant.find('.')
        if dot < 0:
            dot = len(mant)
        m16 = mant.replace('.', '')
        val = (Decimal(int(m16, 16)) *
               (Decimal(2) ** (e - 4 * (len(m16) - dot))))
        ed, ee = _dec_digits(val)
        # hex form carries no decimal scale: use the largest quantum
        # exponent that still represents the value exactly
        while ee < 0 and ed.endswith('0'):
            ed = ed[:-1]
            ee += 1
        cls, ds, ex, er = quantize(ed, ee, w, mode, sign)
        return 1, sign, cls, ds, ex, j, er
    # decimal form
    intdig = ''
    fracdig = ''
    j = i
    while j < len(s) and j < lim and s[j].isdigit():
        intdig += s[j]
        j += 1
    if j < len(s) and j < lim and s[j] == '.':
        j += 1
        while j < len(s) and j < lim and s[j].isdigit():
            fracdig += s[j]
            j += 1
    if not intdig and not fracdig:
        return 0, sign, 0, '', 0, start, 0
    ev = 0
    if j < len(s) and s[j] in 'eE':
        k = j + 1
        eneg = False
        if k < len(s) and s[k] in '+-':
            eneg = s[k] == '-'
            k += 1
        d = ''
        while k < len(s) and s[k].isdigit():
            d += s[k]
            k += 1
        if d:
            ev = min(int(d), 10 ** 6)
            ev = -ev if eneg else ev
            j = k
    digits = (intdig + fracdig).lstrip('0')
    exp = ev - len(fracdig)
    if digits == '':
        # zero keeps the quantum of the digit string
        qmin = TYPES[w][1] - (TYPES[w][0] - 1)
        qmax = TYPES[w][2] - (TYPES[w][0] - 1)
        return 1, sign, 0, '0', max(qmin, min(qmax, exp)), j, 0
    cls, ds, ex, er = quantize(digits, exp, w, mode, sign)
    return 1, sign, cls, ds, ex, j, er


def _dec_digits(val):
    """exact Decimal -> (digit string without leading zeros, exp)"""
    t = val.as_tuple()
    digs = ''.join(str(x) for x in t.digits)
    ds = digs.lstrip('0')
    if not ds:
        return '0', 0
    return ds, t.exponent + (len(digs) - len(ds))


# ----- printf conversion body (C23 7.23.6.1 with H / D / DD) ------------

def _up(nxt, sticky, last, mode, sign):
    """precision-rounding decision: increment the kept digits?"""
    if mode == 0:
        if nxt > '5':
            return True
        if nxt < '5':
            return False
        return sticky or (last & 1) == 1
    if mode == 1:
        return sign == 1 and (nxt != '0' or sticky)
    if mode == 2:
        return sign == 0 and (nxt != '0' or sticky)
    if mode == 3:
        return False
    return nxt >= '5'


def _round_sig(d, q, r, mode, sign):
    """keep r significant digits of d (digit string, exponent q)"""
    n = len(d)
    if n <= r:
        return d, q
    sticky = any(c != '0' for c in d[r + 1:])
    if not _up(d[r], sticky, int(d[r - 1]), mode, sign):
        return d[:r], q + (n - r)
    kept = d[:r]
    i = r - 1
    while i >= 0 and kept[i] == '9':
        kept = kept[:i] + '0' + kept[i + 1:]
        i -= 1
    if i >= 0:
        kept = kept[:i] + chr(ord(kept[i]) + 1) + kept[i + 1:]
        return kept, q + (n - r)
    return '1' + '0' * (r - 1), q + (n - r) + 1


def _round_frac(d, q, P, mode, sign):
    """keep P digits after the decimal point"""
    n = len(d)
    ipos = n + q
    j = ipos + P
    if j < 0:
        if (mode == 2 and sign == 0) or (mode == 1 and sign == 1):
            return '1', -P
        return '0', 0
    if j >= n:
        return d, q
    nq = q + (n - j)
    if not _up(d[j], any(c != '0' for c in d[j + 1:]),
               int(d[j - 1]) if j > 0 else 0, mode, sign):
        if j == 0:
            return '0', 0
        return d[:j], nq
    if j == 0:
        return '1', nq
    kept = list(d[:j])
    i = j - 1
    while i >= 0 and kept[i] == '9':
        kept[i] = '0'
        i -= 1
    if i < 0:
        return '1' + '0' * j, nq
    kept[i] = chr(ord(kept[i]) + 1)
    return ''.join(kept), nq


def _fmt_fixed(d, q, P, alt):
    """d (digit string) with exponent q, P digits after the point"""
    n = len(d)
    ipos = n + q if d != '0' else 1
    out = []
    if ipos <= 0:
        out.append('0')
    else:
        m = min(ipos, n)
        out.append(d[:m])
        out.append('0' * (ipos - m))
    if P > 0 or alt:
        out.append('.')
    for k in range(1, P + 1):
        idx = ipos - 1 + k
        out.append(d[idx] if 0 <= idx < n else '0')
    return ''.join(out)


def _fmt_sci(d, R, X, alt, upper, mindig):
    out = [d[0]]
    if R > 1 or alt:
        out.append('.')
        for k in range(1, R):
            out.append(d[k] if k < len(d) else '0')
    e = abs(X)
    b = ''
    while True:
        b += chr(ord('0') + e % 10)
        e //= 10
        if e == 0:
            break
    b = b[::-1]
    while len(b) < mindig:
        b = '0' + b
    out.append('E' if upper else 'e')
    out.append('-' if X < 0 else '+')
    out.append(b)
    return ''.join(out)


def _strip(s):
    """Strip trailing zeros (and a trailing '.') from the mantissa only;
    the exponent of a scientific-notation string is never touched."""
    for k in range(len(s)):
        if s[k] in 'eE':
            return s[:k].rstrip('0').rstrip('.') + s[k:]
    return s.rstrip('0').rstrip('.') if '.' in s else s


def fmt_value(sign, d, q, conv, prec, alt, upper, ptype, mode=0):
    """Body of a printf conversion (no sign, no padding)."""
    n = 1 if d == '0' else len(d)
    if conv == 'a' or conv == 'A':
        # C23 7.23.6.1: for a/A with H/D/DD an explicit precision P is
        # honored only when 0 < P < p; otherwise the default rule.
        if prec is not None and 0 < prec < ptype and d != '0':
            d, q = _round_sig(d, q, prec, mode, sign)
        n = len(d)
        X = q if d == '0' else q + n - 1
        if q <= 0 and q >= -(n + 5):
            return _fmt_fixed(d, q, -q, alt)
        return _fmt_sci(d, n, X, alt, upper, 1)
    if conv == 'e' or conv == 'E':
        if prec is not None:
            P = prec
        else:
            P = max(0, -q) if d == '0' else n - 1
        if d != '0':
            d, q = _round_sig(d, q, P + 1, mode, sign)
            n = len(d)
        X = 0 if d == '0' else q + n - 1
        return _fmt_sci(d, P + 1, X, alt, upper, 2)
    if conv == 'f' or conv == 'F':
        P = prec if prec is not None else max(0, -q)
        d, q = _round_frac(d, q, P, mode, sign)
        return _fmt_fixed(d, q, P, alt)
    # g / G
    P = 6 if prec is None else max(1, prec)
    if d != '0':
        d, q = _round_sig(d, q, P, mode, sign)
        n = len(d)
    X = 0 if d == '0' else q + n - 1
    if X < -4 or X >= P:
        s = _fmt_sci(d, P, X, alt, upper, 2)
        return s if alt else _strip(s)
    s = _fmt_fixed(d, q, P - 1 - X, alt)
    return s if alt else _strip(s)


_FMT_RE = re.compile(
    r'^%([-+ 0#]*)(\d*)(?:\.(\d+))?([HDA]|DD)([aAeEfFgG])$')


def format_conv(w, fmt, s, mode=0):
    """Output of printf(fmt, strtodN(s)) for a format like '%+20.3Df'.

    The format must be exactly one conversion with the H / D / DD
    length modifier.  Specials (Inf / NaN) print as inf / nan with the
    sign and are always space-padded, never zero-padded.
    """
    alt = '#' in fmt
    m = _FMT_RE.match(fmt)
    assert m, fmt
    flags, width_s, prec_s, _lm, conv = m.groups()
    prec = None if prec_s is None else int(prec_s)
    width = int(width_s) if width_s else 0
    upper = conv.isupper()
    p = TYPES[w][0]
    sign, cls, d, q, _end, _er = parse_str(s, w, mode)[1:]
    if cls == 2:
        body = 'INF' if upper else 'inf'
    elif cls == 3:
        body = 'NAN' if upper else 'nan'
    else:
        body = fmt_value(sign, d, q, conv, prec, alt, upper, p, mode)
    if sign:
        s = '-' + body
    elif '+' in flags:
        s = '+' + body
    elif ' ' in flags:
        s = ' ' + body
    else:
        s = body
    width = int(width_s) if width_s else 0
    if width > len(s):
        pad = ' ' * (width - len(s))
        if cls == 2 or cls == 3:
            s = (s + pad) if '-' in flags else (pad + s)
        elif '-' in flags:
            s = s + pad
        elif '0' in flags:
            z = '0' * (width - len(s))
            s = (s[0] + z + s[1:]) if s[0] in '+-' else ('0' * (width - len(s)) + s)
        else:
            s = pad + s
    return s
