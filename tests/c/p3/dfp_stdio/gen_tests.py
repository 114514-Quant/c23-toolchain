#!/usr/bin/env python3
import random
import re
"""Generate the PH3-DFP-STDIO test files (.c) and their .expected files.

Every .expected line comes from oracle.py, an independent re-implementation
of the C23 decimal floating-point printf/scanf/strtodN/strfromdN rules --
never from the libc under test.

Case DSL (each case emits one output line):
  ("pf",  w, fmt, s)            printf(fmt, strtodN(s))
  ("pft", w, pre, fmt, s, post) same, with literal text around it
  ("ret", w, fmt, s)            printf return value: body|count
  ("sc",  w, fmt, buf, outfmt)  sscanf(buf, fmt, &d): r=N|value
  ("st",  s)                    strtod64: endptr-offset|value|ERANGE
  ("wc",  w, s)                 wcstodN: endptr-offset|value
  ("wp",  w, fmt, s)            swprintf: ret|wide string
  ("ws",  w, fmt, buf, outfmt)  swscanf(buf, fmt, &d): r=N|value
  ("sf",  w, fmt, s)            strfromdN(buf, 64, fmt, v): ret|string
  ("rm",  w, mode, fmt, s)      fe_dec_setround(mode) then printf
"""
import decimal
import oracle

TY = {32: '_Decimal32', 64: '_Decimal64', 128: '_Decimal128'}
ST = {32: 'strtod32', 64: 'strtod64', 128: 'strtod128'}
WC = {32: 'wcstod32', 64: 'wcstod64', 128: 'wcstod128'}
SF = {32: 'strfromd32', 64: 'strfromd64', 128: 'strfromd128'}
AFMT = {32: '%Ha', 64: '%Da', 128: '%DDa'}


def cstr(s):
    out = ''
    for ch in s:
        if ch == '\\':
            out += '\\\\'
        elif ch == '"':
            out += '\\"'
        else:
            out += ch
    return '"%s"' % out


def wcstr(s):
    return 'L' + cstr(s)


def eff_buf(buf, width):
    """The part of buf a %Wf conversion may consume (ws skip is free)."""
    i = 0
    while i < len(buf) and buf[i] in ' \t\n\v\f\r':
        i += 1
    return buf[i:i + width] if width else buf[i:]


def split_fmt(fmt):
    """(literal prefix, conversion) for a fmt ending in one %D conversion."""
    i = fmt.rindex('%')
    return fmt[:i], fmt[i:]


def sc_ret(fmt, buf):
    """sscanf return value for one %D conversion of buf."""
    prefix, _conv = split_fmt(fmt)
    stripped = buf[len(prefix):].strip(' \t\n\v\f\r')
    if stripped == '':
        return -1
    return 1 if oracle.parse_str(stripped, 64)[0] else 0


def sc_value(w, outfmt, fmt, buf):
    """Value sscanf leaves in d, formatted with outfmt."""
    prefix, conv = split_fmt(fmt)
    m = re.match(r'%?(\d*)', conv[1:])
    width = int(m.group(1)) if m and m.group(1) else 0
    eff = eff_buf(buf[len(prefix):], width)
    ok = oracle.parse_str(eff, w)[0]
    return oracle.format_conv(w, outfmt, eff if ok else '0')


def sf_line(w, fmt, s):
    """strfromdN(buf, 64, fmt, v): ret|buffer (n=64, never truncated)."""
    import re
    m = re.fullmatch(r'%(?:\.(\d+))?([aAeEfFgG])', fmt)
    assert m, fmt
    prec_s, conv = m.group(1), m.group(2)
    prec = None if prec_s is None else int(prec_s)
    ok, sign, cls, d, q, _e, _r = oracle.parse_str(s, w)
    assert ok and cls <= 1, 'strfrom tests use finite values only'
    body = oracle.fmt_value(sign, d, q, conv, prec, False, conv.isupper(),
                            oracle.TYPES[w][0], 0)
    sf_crosscheck(w, fmt, s, ('-' if sign else '') + body)
    return '%d|%s' % (len(body) + (1 if sign else 0),
                      ('-' if sign else '') + body)


def emit_conv(w, fmt, s):
    return ('\tprintf(%s, %s(%s, 0));' % (cstr(fmt), ST[w], cstr(s)),
            "\tputchar('\\n');")


def _norm_g(s):
    """Canonical form for cross-checking %g-style output: drop trailing
    fractional zeros (and a bare trailing point) from the mantissa, on
    both the oracle's and Python's answer.  Python's Decimal 'g' keeps
    one trailing '.0' where C removes the point entirely; that count is
    not what this check is about -- value and notation choice are."""
    if 'e' in s or 'E' in s:
        k = s.find('e') if 'e' in s else s.find('E')
        body, exp = s[:k], s[k:]
    else:
        body, exp = s, ''
    if '.' in body:
        body = body.rstrip('0').rstrip('.')
    return body + exp


ROUNDS_PY = {0: decimal.ROUND_HALF_EVEN, 1: decimal.ROUND_FLOOR,
             2: decimal.ROUND_CEILING, 3: decimal.ROUND_DOWN,
             4: decimal.ROUND_HALF_UP}

_E1 = re.compile(r'e([+-])(\d)$')


def _c_exp(s):
    """Python's Decimal formatting writes one exponent digit where C
    requires at least two; pad it."""
    return _E1.sub(r'e\g<1>0\g<2>', s)


def _py_g(v, p, mode):
    """C %g on a Decimal, implementing the C style rule directly:
    style e iff the rounded exponent X < -4 or X >= P, else style f
    with P-1-X fraction digits; trailing zeros stripped either way.
    (Python's own Decimal 'g' picks scientific in cases C keeps fixed,
    e.g. Decimal('20330') with .6g, so format(v, 'g') is not usable.)"""
    with decimal.localcontext() as ctx:
        ctx.rounding = ROUNDS_PY[mode]
        ctx.prec = 100
        if not v:
            return '0'
        x = v.adjusted()
        r = v.quantize(decimal.Decimal(1).scaleb(x - p + 1))
        xr = r.adjusted()
        if xr < -4 or xr >= p:
            out = format(r, '.%de' % (p - 1))
            mant, exp = out.split('e')
            if '.' in mant:
                mant = mant.rstrip('0').rstrip('.')
            return _c_exp(mant + 'e' + exp)
        out = format(r, '.%df' % (p - 1 - xr))
        if '.' in out:
            out = out.rstrip('0').rstrip('.')
        return out


def py_ref(s, conv, p, mode=0):
    """Independent C-format reference: round with Python's decimal
    quantize semantics (the mode's rounding at the target exponent),
    then render like printf."""
    with decimal.localcontext() as ctx:
        ctx.rounding = ROUNDS_PY[mode]
        v = decimal.Decimal(s)
        if conv == 'f':
            return format(v, '.%df' % p)
        if conv == 'e':
            return _c_exp(format(v, '.%de' % p))
        return _py_g(v, p, mode)


def check_ref(w, what, fmt, s, expected, mode=0):
    """Compare the oracle against py_ref; a disagreement means the
    oracle itself is wrong: abort instead of writing a bad .expected."""
    m = re.fullmatch(r'%([+ 0#-]*)(\d*)(?:\.(\d+))?([HDA]|DD)([aAeEfFgG])', fmt)
    if not m:
        return
    flags, width, prec_s, _lm, conv = m.groups()
    if flags or width or prec_s is None or not conv.islower() or conv == 'a':
        return
    py = py_ref(s, conv, int(prec_s), mode)
    if py != expected:
        raise SystemExit('oracle/Python disagreement for %s(%r, %r): '
                         'oracle %r, Python %r' % (what, s, fmt, expected, py))


def crosscheck(w, fmt, s, expected, mode=0):
    check_ref(w, 'printf', fmt, s, expected, mode)


def sf_crosscheck(w, fmt, s, expected):
    """Same independence check as crosscheck(), for strfromdN's
    length-modifier-free format strings."""
    m = re.fullmatch(r'%(?:\.(\d+))?([aAeEfFgG])', fmt)
    prec_s, conv = m.groups()
    if prec_s is None or not conv.islower() or conv == 'a':
        return
    exp = py_ref(s, conv, int(prec_s))
    if exp != expected:
        raise SystemExit('oracle/Python disagreement for strfromd%d(%r, %r):'
                         ' oracle %r, Python %r'
                         % (w, s, fmt, expected, exp))


def emit_case(case):
    """returns (expected_line, [c statement lines])"""
    kind = case[0]
    c = []
    if kind == 'pf':
        _, w, fmt, s = case
        a, b = emit_conv(w, fmt, s)
        exp = oracle.format_conv(w, fmt, s)
        crosscheck(w, fmt, s, exp)
        return exp, [a, b]
    if kind == 'pft':
        _, w, pre, fmt, s, post = case
        a, b = emit_conv(w, fmt, s)
        body = oracle.format_conv(w, fmt, s)
        crosscheck(w, fmt, s, body)
        c = ['\tprintf(%s, %s(%s, 0));' %
             (cstr(pre + fmt + post), ST[w], cstr(s)),
             "\tputchar('\\n');"]
        return pre + body + post, c
    if kind == 'ret':
        _, w, fmt, s = case
        body = oracle.format_conv(w, fmt, s)
        return '%s|%d' % (body, len(body)), [
            '\t{ int r = printf(%s, %s(%s, 0));' % (cstr(fmt), ST[w], cstr(s)),
            "\t  printf(\"|%d\\n\", r); }"]
    if kind == 'st':
        _, s = case
        ok, _sg, _cl, _d, _q, end, er = oracle.parse_str(s, 64)
        return '%d|%s|%d' % (end, oracle.format_conv(64, '%Da', s), er), [
            '\t{ static const char t[] = %s; char *e; _Decimal64 v;' % cstr(s),
            '\t  errno = 0; v = strtod64(t, &e);',
            '\t  printf("%d|%Da|%d", (int)(e - t), v, errno == ERANGE);',
            "\t  putchar('\\n'); }"]
    if kind == 'sc':
        _, w, fmt, buf, outfmt = case
        r = sc_ret(fmt, buf)
        val = sc_value(w, outfmt, fmt, buf)
        return 'r=%d|%s' % (r, val), [
            '\t{ %s d = 0; int r = sscanf(%s, %s, &d);' %
            (TY[w], cstr(buf), cstr(fmt)),
            "\t  printf(\"r=%d|\", r); printf(" + cstr(outfmt) + ", d);",
            "\t  putchar('\\n'); }"]
    if kind == 'ws':
        _, w, fmt, buf, outfmt = case
        r = sc_ret(fmt, buf)
        val = sc_value(w, outfmt, fmt, buf)
        return 'r=%d|%s' % (r, val), [
            '\t{ %s d = 0; int r = swscanf(%s, %s, &d);' %
            (TY[w], wcstr(buf), wcstr(fmt)),
            "\t  printf(\"r=%d|\", r); printf(" + cstr(outfmt) + ", d);",
            "\t  putchar('\\n'); }"]
    if kind == 'wc':
        _, w, s = case
        ok, _sg, _cl, _d, _q, end, _er = oracle.parse_str(s, w)
        val = oracle.format_conv(w, AFMT[w], s if ok else '0')
        return '%d|%s' % (end, val), [
            '\t{ static const wchar_t t[] = %s; %s v; wchar_t *e;' %
            (wcstr(s), TY[w]),
            '\t  v = %s(t, &e);' % WC[w],
            '\t  printf("%s", (int)(e - t), v);' % ('%d|' + AFMT[w]),
            "\t  putchar('\\n'); }"]
    if kind == 'wp':
        _, w, fmt, s = case
        body = oracle.format_conv(w, fmt, s)
        return '%d|%s' % (len(body), body), [
            '\t{ wchar_t b[64]; int r = swprintf(b, 64, %s, %s(%s, 0));' %
            (wcstr(fmt), ST[w], cstr(s)),
            '\t  printf("%d|%ls", r, b);',
            "\t  putchar('\\n'); }"]
    if kind == 'sf':
        _, w, fmt, s = case
        return sf_line(w, fmt, s), [
            '\t{ char b[64]; int r = %s(b, 64, %s, %s(%s, 0));' %
            (SF[w], cstr(fmt), ST[w], cstr(s)),
            '\t  printf("%d|%s", r, b);',
            "\t  putchar('\\n'); }"]
    if kind == 'rm':
        _, w, mode, fmt, s = case
        a, b = emit_conv(w, fmt, s)
        exp = '%s' % oracle.format_conv(w, fmt, s, mode)
        check_ref(w, 'printf-rm', fmt, s, exp, mode)
        return exp, [
            '\t{ int old = fe_dec_getround();',
            '\t  fe_dec_setround(%d);' % mode,
            a,
            b,
            '\t  fe_dec_setround(old); }']
    raise AssertionError(case)


def emit_file(name, features, desc, cases):
    inc = ['<stdio.h>', '<stdlib.h>', '<errno.h>', '<string.h>']
    if any(c[0] in ('wc', 'wp', 'ws') for c in cases):
        inc.append('<wchar.h>')
    if any(c[0] == 'rm' for c in cases):
        inc.append('<fenv.h>')
    lines = ['// FEATURES: %s' % features,
             '// MODE: run',
             '// ORACLE: none',
             '// %s' % desc,
             '// Generated by gen_tests.py; expected output comes from',
             '// oracle.py (an independent C23 implementation).',
             '#ifdef __DEC32_MANT_DIG__']
    lines += ['#include %s' % i for i in inc]
    lines += ['', 'int main(void)', '{']
    exps = []
    for k, case in enumerate(cases):
        lines.append('\t/* %d */' % (k + 1))
        exp, code = emit_case(case)
        lines += code
        lines.append('')
        exps.append(exp)
    lines += ['\treturn 0;', '}',
              '#endif /* __DEC32_MANT_DIG__ */']
    with open(name + '.c', 'w') as f:
        f.write('\n'.join(lines) + '\n')
    with open(name + '.expected', 'w') as f:
        f.write('\n'.join(exps) + '\n')
    print('%s: %d cases' % (name, len(cases)))


CASES = []


def T(name, features, desc, cases):
    CASES.append((name, features, desc, cases))


# --------------------------------------------------------------- printf %D
T('dfp01_printf64', 'libc.stdio.printf',
  'printf %D conversions (f e g a, uppercase) on _Decimal64: basic '
  'values, quantum, negatives, wide exponent range',
  [('pf', 64, f, s) for (s, f) in [
      ('1.5', '%Df'), ('1.5', '%De'), ('1.5', '%Dg'), ('1.5', '%Da'),
      ('-2.75', '%Df'), ('-2.75', '%De'), ('-2.75', '%Dg'),
      ('0.00', '%Df'), ('0.00', '%Da'), ('0.00', '%Dg'),
      ('1.50', '%Df'), ('1.50', '%Da'),
      ('1e10', '%Df'), ('1e10', '%De'), ('1e10', '%Dg'),
      ('123.456', '%Df'), ('123.456', '%De'), ('123.456', '%Dg'),
      ('0.001', '%Df'), ('0.001', '%De'), ('0.001', '%Dg'),
      ('-0', '%Df'), ('-0', '%De'),
      ('1e-10', '%Df'), ('1e-10', '%De'), ('1e-10', '%Dg'),
      ('9.87654321e100', '%De'), ('9.87654321e100', '%Dg'),
      ('1e-300', '%De'), ('1e-300', '%Dg'),
      ('1e15', '%Dg'), ('1e-100', '%Dg'), ('1e96', '%Dg'),
      ('-9.87654321e-100', '%Dg'), ('9.999999e96', '%Dg'),
      ('255.0', '%DA'), ('255.0', '%DE'), ('255.0', '%DG'),
      ('255.0', '%DF'),
  ]])

T('dfp02_printf32', 'libc.stdio.printf',
  'printf %H conversions on _Decimal32: precision-7 values, max range, '
  'subnormals, quantum',
  [('pf', 32, '%Hf', '1.5'), ('pf', 32, '%He', '1.5'),
   ('pf', 32, '%Hg', '1.5'), ('pf', 32, '%Ha', '1.5'),
   ('pf', 32, '%Hf', '0.1'), ('pf', 32, '%He', '1.5'),
   ('pf', 32, '%Hg', '0.1'), ('pf', 32, '%Ha', '3.141592'),
   ('pf', 32, '%Hf', '3.141592'), ('pf', 32, '%Hg', '3.141592'),
   ('pf', 32, '%He', '1e-101'), ('pf', 32, '%Ha', '1e-101'),
   ('pf', 32, '%Hf', '12345.5'), ('pf', 32, '%Hg', '12345.5'),
   ('pf', 32, '%Hf', '0.00'), ('pf', 32, '%Ha', '0.00'),
   ('pf', 32, '%Hf', '-7.25'), ('pf', 32, '%He', '-7.25'),
   ('pf', 32, '%He', '1e-95'), ('pf', 32, '%Hf', '1e-95'),
   ('pf', 32, '%He', '9.999999e96'), ('pf', 32, '%Hg', '9.999999e96'),
   ('pf', 32, '%Hg', '1e20'), ('pf', 32, '%Hg', '1e15'),
   ('pf', 32, '%Hg', '9.876543e-90'), ('pf', 32, '%.5Hg', '1e15')])

T('dfp03_printf128', 'libc.stdio.printf',
  'printf %DD conversions on _Decimal128: 34-digit precision, huge and '
  'tiny exponents, quantum',
  [('pf', 128, '%DDf', '1.5'), ('pf', 128, '%DDe', '1.5'),
   ('pf', 128, '%DDg', '1.5'), ('pf', 128, '%DDa', '1.5'),
   ('pf', 128, '%DDf', '0.1'), ('pf', 128, '%DDg', '1.5'),
   ('pf', 128, '%DDf', '1234567890.123456789'),
   ('pf', 128, '%DDg', '1234567890.123456789'),
   ('pf', 128, '%DDe', '1e-6000'), ('pf', 128, '%DDg', '1e-6000'),
   ('pf', 128, '%DDg', '1.5e1000'), ('pf', 128, '%DDg', '9.87654321e4000'),
   ('pf', 128, '%.10DDg', '1e15'), ('pf', 128, '%.10DDg', '1.5e1000'),
   ('pf', 128, '%DDA', '255.0'), ('pf', 128, '%DDf', '0.00'),
   ('pf', 128, '%DDa', '0.00'), ('pf', 128, '%DDf', '-7.25'),
   ('pf', 128, '%DDe', '-7.25')])

T('dfp04_printf_flags', 'libc.stdio.printf',
  'printf width, precision and flags (+ space 0 - #) with H/D/DD',
  [('pft', 64, 'x=', '%+20.3Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%-20.3Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%20.3Df', '-1.5', '|y'),
   ('pft', 64, 'x=', '%+020.3Df', '-1.5', '|y'),
   ('pft', 64, 'x=', '% 20.3Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%+.5De', '1.5', '|y'),
   ('pft', 64, 'x=', '%.10Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%.0Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%#.0Df', '1.5', '|y'),
   ('pft', 64, 'x=', '%.3Dg', '0.000123456789', '|y'),
   ('pf', 64, '%.12Dg', '123456789.0'),
   ('pf', 64, '%.2Dg', '0.001'),
   ('pf', 32, '%.2Ha', '3.141592'),
   ('pf', 32, '%15Hf', '1.5'),
   ('pf', 32, '%-15He', '-1.5'),
   ('pf', 64, '%08.1Df', '2.5'),
   ('pf', 64, '%+#.3Dg', '1.5'),
   ('pf', 64, '% .1Df', '-1.5'),
   ('pf', 128, '%25.20DDf', '0.1'),
   ('pf', 64, '%.10Dg', '1e15'),
   ('pf', 64, '%#Dg', '1e10'),
   ('pf', 64, '%#.3Dg', '9.87654321e100'),
   ('pf', 128, '%#DDg', '1e-6000')])

T('dfp05_printf_specials', 'libc.stdio.printf',
  'printf of Inf and NaN in every conversion and width/flag combination',
  [('pf', 64, '%Df', 'inf'), ('pf', 64, '%De', 'inf'),
   ('pf', 64, '%Dg', 'inf'), ('pf', 64, '%Da', 'inf'),
   ('pf', 64, '%Df', '-inf'), ('pf', 64, '%DE', '-inf'),
   ('pf', 64, '%Df', 'nan'), ('pf', 64, '%Dg', 'nan'),
   ('pf', 64, '%DA', 'inf'), ('pf', 64, '%DE', 'nan'),
   ('pf', 64, '%+Df', 'inf'), ('pf', 64, '% Df', 'inf'),
   ('pf', 64, '%12Df', 'inf'), ('pf', 64, '%-12Df', 'nan'),
   ('pf', 64, '%012Df', '-inf'), ('pf', 32, '%Hf', 'inf'),
   ('pf', 32, '%Hf', '-nan'), ('pf', 128, '%DDf', 'inf'),
   ('pf', 128, '%DDg', '-inf'), ('pf', 128, '%DDa', 'nan'),
   ('pf', 64, '%Df', '-0'), ('pf', 64, '%De', '-0'),
   ('pf', 64, '%Dg', '-0'), ('pf', 64, '%Da', '-0')])

T('dfp06_printf_ret', 'libc.stdio.printf',
  'printf return value: number of characters written',
  [('ret', 64, '%Df', '1.5'),
   ('ret', 64, '%.20Df', '1.5'),
   ('ret', 64, '%20.3Df', '1.5'),
   ('ret', 64, '%De', '-1.5'),
   ('ret', 64, '%Df', '0.00'),
   ('ret', 64, '%Df', 'inf'),
   ('ret', 32, '%Hf', '-7.25'),
   ('ret', 128, '%DDa', '1.5')])

T('dfp07_printf_round', 'libc.stdio.fenv',
  'printf precision rounding under each decimal rounding mode '
  '(fe_dec_setround): ties-to-even, directional, ties-away; every '
  'value below actually requires rounding at the given precision',
  [('rm', 64, m, '%.0Df', v) for m in range(5)
     for v in ('2.5', '3.5', '-2.5', '2.4', '2.6')]
  + [('rm', 64, m, '%.1Df', v) for m in range(5)
     for v in ('2.25', '2.35', '-2.25')]
  + [('rm', 64, m, '%.2De', '1.235') for m in range(5)]
  + [('rm', 64, m, '%.3Dg', '9.945') for m in range(5)]
  + [('rm', 64, m, '%.2Df', '0.995') for m in range(5)]
  + [('rm', 64, m, '%.0Df', '0.5') for m in range(4)]
  + [('rm', 64, m, '%.0Df', '-0.5') for m in range(4)])

# --- random differential cases (fixed seed, reproducible) -----------------
# Values are exact decimal strings with <= p digits and an exponent inside
# the exact-representable range of the type, so strtodN parses them exactly
# and any disagreement between libc and the oracle is a real rounding bug.
_rng = random.Random(20260301)
DIFF_CASES = []
for _w, _pmax, _elo, _ehi in ((32, 7, -25, 25), (64, 16, -20, 20),
                             (128, 34, -20, 20)):
    for _i in range(28):
        _n = _rng.randint(1, _pmax)
        _digits = str(_rng.randint(1, 9)) + ''.join(
            str(_rng.randint(0, 9)) for _ in range(_n - 1))
        _e = _rng.randint(_elo, _ehi)
        _s = '%se%s%d' % (_digits, '+' if _e >= 0 else '', _e)
        _P = _rng.randint(0, 12)
        _lm = {32: 'H', 64: 'D', 128: 'DD'}[_w]
        DIFF_CASES.append(('pf', _w, '%%.%d%se' % (_P, _lm), _s))
        DIFF_CASES.append(('pf', _w, '%%.%d%sf' % (_P, _lm), _s))
        DIFF_CASES.append(('pf', _w, '%%.%d%sg' % (max(1, _P), _lm), _s))
    # the four directional modes: signed values, some with trailing-zero
    # coefficients (quantized values like ...500E17 are exact at lower
    # precision and must not be bumped by UPWARD/DOWNWARD)
    for _m in range(1, 5):
        for _i in range(5):
            _n = _rng.randint(1, _pmax)
            _digits = str(_rng.randint(1, 9)) + ''.join(
                str(_rng.randint(0, 9)) for _ in range(_n - 1))
            if _rng.random() < 0.5:
                _digits += '0' * _rng.randint(1, 3)
            _e = _rng.randint(_elo, _ehi)
            _v = ('-' if _rng.random() < 0.5 else '') + _digits + \
                'e' + ('+' if _e >= 0 else '') + str(_e)
            _P = _rng.randint(0, 12)
            DIFF_CASES.append(('rm', _w, _m, '%%.%d%se' % (_P, _lm), _v))
            DIFF_CASES.append(('rm', _w, _m, '%%.%d%sf' % (_P, _lm), _v))
            DIFF_CASES.append(('rm', _w, _m, '%%.%d%sg' % (max(1, _P), _lm), _v))

T('dfp08_printf_sticky', 'libc.stdio.printf',
  'printf rounding: discarded digits beyond the first one (sticky) '
  'must make ties-to-even round up; exact-half controls stay even',
  [('pf', 64, '%.0Df', '2.51'),
   ('pf', 64, '%.0Df', '2.5000001'),
   ('pf', 64, '%.1Df', '2.2500001'),
   ('pf', 64, '%.0Df', '2.4999999'),
   ('pf', 64, '%.0Df', '2.5'),
   ('pf', 64, '%.0Df', '3.5'),
   ('pf', 64, '%.0Df', '-2.5'),
   ('pf', 64, '%.3De', '2.1925'),
   ('pf', 64, '%.3De', '2192594046E-1'),
   ('pf', 64, '%.0Df', '588525459308E-9'),
   ('pf', 64, '%.3Df', '4565174918E-12'),
   ('pf', 64, '%.6Dg', '-553320594622E9'),
   ('pf', 32, '%.2Hf', '0.0451'),
   ('pf', 32, '%.2Hf', '0.0450001'),
   ('pf', 32, '%.2Hf', '0.045'),
   ('pf', 32, '%.2Hf', '0.0449999'),
   ('pf', 128, '%.0DDf', '2.500000000000000000001'),
   ('pf', 128, '%.0DDf', '2.5'),
   ('pf', 128, '%.0DDf', '2.499999999999999999999')])

T('dfp09_printf_diff', 'libc.stdio.printf',
  'random differential: fixed-seed values across all three widths, '
  '%%e/%%f/%%g with explicit precision, default rounding; the oracle '
  'is cross-checked against Python decimal quantize at generation time',
  DIFF_CASES)

T('dfp10_round_modes', 'libc.stdio.fenv',
  'precision rounding just past / exactly at / just short of half '
  'under every decimal rounding mode (fe_dec_setround)',
  [('rm', 64, m, f, v) for m in range(5)
     for f, vs in (('%.1Df', ('2.2500001', '2.25', '2.2499999')),
                   ('%.0Df', ('2.5000001', '2.5', '2.4999999')),
                   ('%.0Df', ('-2.5000001', '-2.5', '-2.4999999')),
                   ('%.2Df', ('0.0450001', '0.045', '0.0449999')),
                   ('%.3De', ('2.1925001', '2.1925', '2.1924999')))
     for v in vs]
  # values whose discarded digits are all zero: exact at the target
  # precision, so no rounding mode may move them
  + [('rm', w, m, '%.' + p + lm + c, v)
     for w, lm in ((32, 'H'), (64, 'D'), (128, 'DD'))
     for m in range(5)
     for p, c, vs in (('0', 'f', ('7.000', '-7.000')),
                      ('1', 'f', ('2.50', '-2.50')),
                      ('4', 'e', ('1.64050E-17', '-1.64050E-17')),
                      ('2', 'g', ('2.30', '-2.30')),
                      ('3', 'f', ('1.2500', '-1.2500')))
     for v in vs]
  + [('rm', 64, 2, '%.10De', '9640091307500E17'),
     ('rm', 64, 2, '%.7Dg', '97012220E-22')][:2])


T('dfsf01_strfrom', 'libc.stdio.strfrom',
  'strfromd32/64/128: %g scientific-notation stripping, wide exponent '
  'range, precision handling',
  [('sf', 32, '%g', '1.5'), ('sf', 64, '%g', '1e15'),
   ('sf', 64, '%g', '9.87654321e100'), ('sf', 32, '%.3g', '9.876543e-90'),
   ('sf', 128, '%g', '1.5e1000'), ('sf', 128, '%g', '9.87654321e4000'),
   ('sf', 128, '%.10g', '1e15'), ('sf', 64, '%g', '0.000123456789'),
   ('sf', 64, '%e', '9.999999e96'), ('sf', 64, '%.10e', '1e-300'),
   ('sf', 32, '%.5g', '1e20'), ('sf', 64, '%f', '1.5')])

T('dfs01_scanf64', 'libc.stdio.scanf',
  'sscanf %D conversions on _Decimal64: basic values, signs, exponents, '
  'embedded text, return value',
  [('sc', 64, '%Df', '1.5', '%Da'),
   ('sc', 64, '%Df', '-2.75', '%Da'),
   ('sc', 64, '%De', '1.5e10', '%Da'),
   ('sc', 64, '%Dg', '0.001', '%Da'),
   ('sc', 64, '%Da', '1.50', '%Da'),
   ('sc', 64, 'x=%Df', 'x=1.5', '%Da'),
   ('sc', 64, '%Df', '  1.5', '%Da'),
   ('sc', 64, '%Df', '+1.5', '%Da'),
   ('sc', 64, '%Df', '1.5junk', '%Da'),
   ('sc', 64, '%Df', '.5', '%Da'),
   ('sc', 64, '%Df', '-.5e-2', '%Da'),
   ('sc', 64, '%Df', '0.00', '%Da')])

T('dfs01_scanf32_128', 'libc.stdio.scanf',
  'sscanf %H and %DD conversions on _Decimal32/_Decimal128',
  [('sc', 32, '%Hf', '1.5', '%Ha'),
   ('sc', 32, '%He', '-2.75', '%Ha'),
   ('sc', 32, '%Hg', '0.001', '%Ha'),
   ('sc', 32, '%He', '1e-101', '%Ha'),
   ('sc', 128, '%DDf', '1.5', '%DDa'),
   ('sc', 128, '%DDe', '-2.75', '%DDa'),
   ('sc', 128, '%DDg', '0.001', '%DDa'),
   ('sc', 128, '%DDf', '1234567890.123456789', '%DDa')])

T('dfs02_scanf_specials', 'libc.stdio.scanf',
  'sscanf of Inf/NaN, field width, matching failure and input failure',
  [('sc', 64, '%Df', 'inf', '%Da'),
   ('sc', 64, '%Df', '-Infinity', '%Da'),
   ('sc', 64, '%Df', 'nan', '%Da'),
   ('sc', 64, '%Df', '-nan(1)', '%Da'),
   ('sc', 64, '%Df', 'NAN(abc)', '%Da'),
   ('sc', 64, '%5Df', '1.5179', '%Da'),
   ('sc', 64, '%3Df', '-12.5', '%Da'),
   ('sc', 64, '%Df', '', '%Da'),
   ('sc', 64, '%Df', '   ', '%Da'),
   ('sc', 64, '%Df', 'xyz', '%Da'),
   ('sc', 64, '%Df', '0x1.8p3', '%Da'),
   ('sc', 128, '%DDf', 'inf', '%DDa')])

T('dfw01_wcstod', 'libc.wchar.wcstod',
  'wcstod32/64/128: basic values, signs, exponents, endptr, specials',
  [('wc', 32, '1.5'),
   ('wc', 32, '-2.75'),
   ('wc', 64, '1.5e10'),
   ('wc', 64, '0.001'),
   ('wc', 64, '1.50'),
   ('wc', 64, '  1.5xyz'),
   ('wc', 128, '1.5'),
   ('wc', 128, '-2.75e-6000'),
   ('wc', 64, 'inf'),
   ('wc', 64, '-nan'),
   ('wc', 32, '0.00'),
   ('wc', 64, 'junk')])

T('dfw02_wide_io', 'libc.wchar.swprintf',
  'swprintf %D conversions and swscanf %D conversions (wide)',
  [('wp', 64, '%Df', '1.5'),
   ('wp', 64, '%.3Df', '-2.75'),
   ('wp', 64, '%De', '1.5e10'),
   ('wp', 32, '%Hg', '0.001'),
   ('ws', 64, '%Df', '1.5', '%Da'),
   ('ws', 64, '%De', '-2.75', '%Da'),
   ('ws', 32, '%Hf', '1.5', '%Ha'),
   ('ws', 128, '%DDf', '1.5', '%DDa')])
def main():
    total = 0
    for name, features, desc, cases in CASES:
        emit_file(name, features, desc, cases)
        total += len(cases)
    print('total: %d cases in %d files' % (total, len(CASES)))


if __name__ == '__main__':
    main()
