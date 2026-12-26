#!/usr/bin/env python3
"""Generate .c/.expected pairs for tests/c/p3/dfp_math from dm_model.py.

Operand strings: decimal ("1.5", "-2.5e+3"), "inf", "-inf", "nan",
"nan:0x<hex>", "snan:0x<hex>" (leading '-' negates).  Every operand is
packed through the model and emitted as a hex table, so the C side never
parses decimals and never depends on string conversion correctness.

Group spec: (gid, kind, params, cases, mode).  mode is None (leave the
rounding mode alone) or 0..4 (fe_dec_setround before the group).
"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dm_model as M
from decimal import Decimal, Context, ROUND_HALF_EVEN, ROUND_FLOOR, \
    ROUND_CEILING, ROUND_DOWN, ROUND_HALF_UP
import decimal
decimal_Overflow = decimal.Overflow

RM = {0: ROUND_HALF_EVEN, 1: ROUND_FLOOR, 2: ROUND_CEILING,
      3: ROUND_DOWN, 4: ROUND_HALF_UP}


def s2V(bits, s):
    if s == 'inf':
        return M.INF(0)
    if s == '-inf':
        return M.INF(1)
    neg = 0
    t = s
    if t[0] == '-':
        neg = 1
        t = t[1:]
    if t == 'nan':
        return M.mk_nan(bits, neg, 0, 0)
    if t.startswith('snan:'):
        return M.mk_nan(bits, neg, 1, int(t[5:], 16))
    if t.startswith('nan:'):
        return M.mk_nan(bits, neg, 0, int(t[4:], 16))
    d = Context(prec=M.PM[bits]['p'], Emax=M.PM[bits]['emax'],
                Emin=1 - M.PM[bits]['emax'], clamp=1).create_decimal(Decimal(s))
    st = d.as_tuple()
    m = 0
    for dg in st.digits:
        m = m * 10 + dg
    if m == 0:
        return M.ZERO(1 if (st.sign or neg) else 0, st.exponent)
    return M.NUM(1 if (st.sign or neg) else 0, m, st.exponent)


def pair(x):
    return x if isinstance(x, tuple) else (x, 0)


def ctx(bits, mode):
    c = Context(prec=M.PM[bits]['p'], Emax=M.PM[bits]['emax'],
                Emin=1 - M.PM[bits]['emax'], rounding=RM[mode])
    c.traps[decimal_Overflow] = False
    return c


def d2V(bits, d):
    """Decimal result -> model V (assumes finite)."""
    st = d.as_tuple()
    m = 0
    for dg in st.digits:
        m = m * 10 + dg
    if m == 0:
        return M.ZERO(1 if st.sign else 0, st.exponent)
    return M.NUM(1 if st.sign else 0, m, st.exponent)


# kind handlers --------------------------------------------------------------
# each returns (decl_lines, table_specs, body_lines, exp_lines)
# table_specs: list of (name, values, is_str) ; body uses a,b,c / r,ip,e,ret

def emit_group(bits, gid, kind, params, cases, mode):
    N = bits
    W = '_Decimal%d' % bits
    hx = lambda s: M.hexs(bits, s2V(bits, s))
    V = lambda s: s2V(bits, s)
    M.setmode(0 if mode is None else mode)
    decls, tabs, body, exp = [], [], [], []
    n = len(cases)
    setm = ('fe_dec_setround(%d);\n\t\t' % mode) if mode is not None else ''

    if kind == 'arith':
        op = params
        f = {'+': M.f_add, '-': M.f_sub, '*': M.f_mul, '/': M.f_div}[op]
        cx = ctx(bits, mode) if mode is not None else None
        dop = {'+': Context.add, '-': Context.subtract,
               '*': Context.multiply, '/': Context.divide}[op]
        for A, B in cases:
            v, fl = f(bits, V(A), V(B))
            exp.append('%s %x' % (M.hexs(bits, v), fl))
            if v.cls == 1 and cx is not None:
                try:
                    got = dop(cx, Decimal(A), Decimal(B))
                except Exception as e:
                    sys.exit('decimal xcheck %s %s %s: %s' % (A, op, B, e))
                want = Decimal((v.sign,
                                tuple(int(c) for c in str(v.m)), v.exp))
                if got != want:
                    sys.exit('decimal xcheck %s %s %s: model %s vs %s'
                             % (A, op, B, want, got))
        body = ['r = a %s b;' % op, 'dm_p%d(r);' % N, 'dm_flags();']
        return decls, [('A', [hx(c[0]) for c in cases], 1),
                       ('B', [hx(c[1]) for c in cases], 1)], body, exp

    if kind == 'fma':
        for A, B, C in cases:
            v, fl = M.f_fma(bits, V(A), V(B), V(C), bits)
            exp.append('%s %x' % (M.hexs(bits, v), fl))
        body = ['r = fmad%d(a, b, c);' % N, 'dm_p%d(r);' % N, 'dm_flags();']
        decls = ['extern %s fmad%d(%s, %s, %s);' % (W, N, W, W, W)]
        return decls, [('A', [hx(c[0]) for c in cases], 1),
                       ('B', [hx(c[1]) for c in cases], 1),
                       ('C', [hx(c[2]) for c in cases], 1)], body, exp

    if kind in ('call1', 'rint'):
        if kind == 'call1':
            fname = params
            mf = {'sqrtd': lambda b, a: M.f_sqrt(b, a, b),
                  'fabsd': M.f_fabs, 'logbd': M.f_logb,
                  'quantumd': M.f_quantum}[fname]
        else:
            fname = {0: 'ceild', 1: 'floord', 2: 'truncd', 3: 'roundd',
                     4: 'roundevend', 5: 'rintd', 6: 'nearbyintd'}[params]
            mf = lambda b, a: M.f_roundint(b, a, params)
        for c in cases:
            v, fl = mf(bits, V(c))
            exp.append('%s %x' % (M.hexs(bits, v), fl))
        body = ['r = %s%d(a);' % (fname, N), 'dm_p%d(r);' % N, 'dm_flags();']
        decls = ['extern %s %s%d(%s);' % (W, fname, N, W)]
        if fname == 'sqrtd' and mode == 0:
            cx = ctx(bits, mode)
            for c in cases:
                v, fl = mf(bits, V(c))
                if v.cls == 1 and not c.startswith('-'):
                    want = Decimal((v.sign,
                                    tuple(int(x) for x in str(v.m)), v.exp))
                    if cx.sqrt(Decimal(c)) != want:
                        sys.exit('sqrt xcheck %s: model %s' % (c, want))
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'call2':
        fname, sel = params
        if sel is None:
            mf = {'copysignd': M.f_copysign, 'fdimd': M.f_dim,
                  'nextafterd': M.f_nextafter,
                  'quantized': lambda b, a, c: M.f_quantize(b, a, c)}[fname]
        else:
            mf = lambda b, a, c: M.f_minmax(b, a, c, sel)
        for A, B in cases:
            v, fl = mf(bits, V(A), V(B))
            exp.append('%s %x' % (M.hexs(bits, v), fl))
        body = ['r = %s%d(a, b);' % (fname, N), 'dm_p%d(r);' % N,
                'dm_flags();']
        decls = ['extern %s %s%d(%s, %s);' % (W, fname, N, W, W)]
        return decls, [('A', [hx(c[0]) for c in cases], 1),
                       ('B', [hx(c[1]) for c in cases], 1)], body, exp

    if kind == 'modf':
        for a in cases:
            ip, fr, fl = M.f_modf(bits, V(a))
            exp.append('%s %s %x' % (M.hexs(bits, ip), M.hexs(bits, fr), fl))
        body = ['r = modfd%d(a, &ip);' % N, 'dm_p%d(ip);' % N,
                "putchar(' ');", 'dm_p%d(r);' % N, 'dm_flags();']
        decls = ['extern %s modfd%d(%s, %s *);' % (W, N, W, W)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'frexp':
        for a in cases:
            r, e = M.f_frexp(bits, V(a))
            v, fl = pair(r)
            exp.append('%s %s %x' % (M.hexs(bits, v), e, fl))
        body = ['int e;', 'r = frexpd%d(a, &e);' % N, 'dm_p%d(r);' % N,
                'printf(" %d", e);', 'dm_flags();']
        decls = ['extern %s frexpd%d(%s, int *);' % (W, N, W)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind in ('ldexp', 'scalbn', 'scalbln'):
        fname = {'ldexp': 'ldexpd', 'scalbn': 'scalbnd',
                 'scalbln': 'scalblnd'}[kind]
        n = params
        for a in cases:
            v, fl = M.f_ldexp(bits, V(a), n)
            exp.append('%s %x' % (M.hexs(bits, v), fl))
        body = ['r = %s%d(a, %d);' % (fname, N, n),
                'dm_p%d(r);' % N, 'dm_flags();']
        decls = ['extern %s %s%d(%s, %s);' %
                 (W, fname, N, W, 'int' if kind != 'scalbln' else 'long')]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'toll':
        fname, tmode = params
        m = mode if tmode == 'cur' else tmode
        fmt = '%lld' if 'll' in fname else '%ld'
        for a in cases:
            v, fl = M.f_toll(bits, V(a), m)
            exp.append('%d %x' % (v, fl))
        body = ['printf("%s", %s%d(a));' % (fmt, fname, N), 'dm_flags();']
        decls = ['extern long %s %s%d(%s);' %
                 ('long long' if 'll' in fname else 'long', fname, N, W)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'nstep':
        fname = params
        dirv = 1 if fname == 'nextupd' else -1
        for c in cases:
            v, fl = M.f_nextstep(bits, V(c), dirv)
            exp.append('%s %x' % (M.hexs(bits, v), fl))
        body = ['r = %s%d(a);' % (fname, N), 'dm_p%d(r);' % N, 'dm_flags();']
        decls = ['extern %s %s%d(%s);' % (W, fname, N, W)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'int1':
        fname, ctype, fmt = params
        mf = {'ilogbd': M.f_ilogb, 'llogbd': M.f_llogb,
              'llquantexpd': M.f_llquantexp}[fname]
        for a in cases:
            v, fl = mf(bits, V(a))
            exp.append('%d' % v + ' %x' % fl)
        body = ['printf("%s", %s%d(a));' % (fmt, fname, N), 'dm_flags();']
        decls = ['extern %s %s%d(%s);' % (ctype, fname, N, W)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'int2':
        fname = params
        mf = {'totalorderd': M.f_totalorder,
              'totalordermagd': M.f_totalordermag,
              'samequantumd': M.f_samequantum}[fname]
        for A, B in cases:
            v = mf(bits, V(A), V(B))
            exp.append('%d 0' % v)
        if fname == 'samequantumd':
            body = ['printf("%s", %s%d(a, b) != 0);' % ('%d', fname, N),
                    'dm_flags();']
            decls = ['extern _Bool %s%d(%s, %s);' % (fname, N, W, W)]
        else:
            # C23 totalorder/totalordermag take pointers
            body = ['printf("%s", %s%d(&a, &b) != 0);' % ('%d', fname, N),
                    'dm_flags();']
            decls = ['extern _Bool %s%d(const %s *, const %s *);'
                     % (fname, N, W, W)]
        return decls, [('A', [hx(c[0]) for c in cases], 1),
                       ('B', [hx(c[1]) for c in cases], 1)], body, exp

    if kind == 'setp':
        sig = params
        fname = ('setpayloadsigd%d' if sig else 'setpayloadd%d') % bits
        for a in cases:
            ret, v = M.f_setpayloadsig(bits, V(a)) if sig \
                else M.f_setpayload(bits, V(a))
            exp.append('%d %s 0' % (ret, M.hexs(bits, v)))
        body = ['ret = %s(&r, a);' % fname,
                'printf("%d ", ret);', 'dm_p%d(r);' % bits, 'dm_flags();']
        decls = ['extern int %s(_Decimal%d *, _Decimal%d);' % (fname, bits, bits)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'getp':
        for a in cases:
            v = M.f_getpayload(bits, V(a))
            exp.append('%s 0' % M.hexs(bits, v))
        body = ['r = getpayloadd%d(&a);' % bits, 'dm_p%d(r);' % bits,
                'dm_flags();']
        decls = ['extern _Decimal%d getpayloadd%d(const _Decimal%d *);'
                 % (bits, bits, bits)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'canon':
        for a in cases:
            exp.append('0 %s 0' % M.hexs(bits, V(a)))
        body = ['ret = canonicalized%d(&r, &a);' % bits,
                'printf("%d ", ret);', 'dm_p%d(r);' % bits, 'dm_flags();']
        decls = ['extern int canonicalized%d(_Decimal%d *, const _Decimal%d *);'
                 % (bits, bits, bits)]
        return decls, [('A', [hx(c) for c in cases], 1)], body, exp

    if kind == 'encdec':
        sub = params
        if sub == 'enc':
            for s in cases:
                exp.append(M.dpd_encode_hex(bits, V(s)))
            if bits == 128:
                body = ['unsigned char eb[16];', 'int j;',
                        'encodedecd128(eb, &a);',
                        'for (j = 15; j >= 0; j--) printf("%02x", eb[j]);',
                        "putchar('\\n');"]
                decls = ['extern void encodedecd128(unsigned char *, '
                         'const _Decimal128 *);']
            else:
                body = ['unsigned char eb[8];', 'int j;',
                        'encodedecd64(eb, &a);',
                        'for (j = 7; j >= 0; j--) printf("%02x", eb[j]);',
                        "putchar('\\n');"]
                decls = ['extern void encodedecd64(unsigned char *, '
                         'const _Decimal64 *);']
            return decls, [('A', [hx(c) for c in cases], 1)], body, exp
        for s in cases:
            exp.append(M.hexs(bits, M.dpd_decode_V(bits, int(s, 16))))
        nb = bits // 8
        if bits == 128:
            decls = ['extern void decodedecd128(_Decimal128 *, '
                     'const unsigned char *);']
        else:
            decls = ['extern void decodedecd64(_Decimal64 *, '
                     'const unsigned char *);']
        body = ['unsigned char eb[%d];' % nb, 'int j;',
                'for (j = 0; j < %d; j++) {' % nb,
                '    int hv = A[i][2 * j], lv = A[i][2 * j + 1];',
                "    eb[%d - j] = (unsigned char)((hv - (hv <= '9' ? '0' : 'a' - 10)) * 16 +"
                % (nb - 1),
                "                                 (lv - (lv <= '9' ? '0' : 'a' - 10)));",
                '}',
                'decodedecd%d(&r, eb);' % bits,
                'dm_p%d(r);' % bits,
                "putchar('\\n');"]
        return decls, [('A', list(cases), 1)], body, exp

    if kind == 'nan':
        for s in cases:
            v = M.f_nanparse(bits, s)
            exp.append('%s 0' % M.hexs(bits, v))
        body = ['r = nand%d(A[i]);' % bits, 'dm_p%d(r);' % bits,
                'dm_flags();']
        decls = ['extern _Decimal%d nand%d(const char *);' % (bits, bits)]
        return decls, [('A', list(cases), 1)], body, exp

    raise SystemExit('unknown kind ' + kind)


def build_file(spec):
    bits = spec['bits']
    W = '_Decimal%d' % bits
    out_c = []
    out_e = []
    decls = []
    for gid, kind, params, cases, mode in spec['groups']:
        d, tabs, body, exp = emit_group(bits, gid, kind, params, cases, mode)
        decls += d
        out_c.append('\t/* %s */' % gid)
        out_c.append('\t{')
        for name, vals, is_str in tabs:
            out_c.append('\t\tstatic const char *%s[] = {' % name)
            for v in vals:
                out_c.append('\t\t\t"%s",' % v)
            out_c.append('\t\t};')
        out_c.append('\t\t%s a, b, c, r, ip;' % W)
        out_c.append('\t\tint e, ret;')
        out_c.append('\t\tprintf("g:%s\\n");' % gid)
        if mode is not None:
            out_c.append('\t\tfe_dec_setround(%d);' % mode)
        out_c.append('\t\tfor (i = 0; i < %d; i++) {' % len(cases))
        for name, vals, is_str in tabs:
            if is_str:
                out_c.append('\t\t\tdm_hex%d(%s[i], &%s);'
                             % (bits, name, 'abc'[['A', 'B', 'C'].index(name)]))
        for ln in body:
            out_c.append('\t\t\t' + ln)
        out_c.append('\t\t}')
        out_c.append('\t}')
        out_e.append('g:%s' % gid)
        out_e += exp
    hdr = ['/* Generated by gen_expected.py; do not edit. */',
           '// FEATURES: libc.math.dfp-math',
           '// MODE: run',
           '#include <stdio.h>',
           '#include "dm_math_util.h"',
           '']
    seen = set()
    for d in decls:
        if d not in seen:
            seen.add(d)
            hdr.append(d)
    hdr += ['', 'int main(void)', '{', '\tint i;', '']
    return hdr + out_c + ['\treturn 0;', '}'], out_e


def main():
    import specs
    for spec in specs.SPECS:
        c, e = build_file(spec)
        base = os.path.join(HERE, spec['name'])
        with open(base + '.c', 'w') as f:
            f.write('\n'.join(c) + '\n')
        with open(base + '.expected', 'w') as f:
            f.write('\n'.join(e) + '\n')
        print('%s: %d lines' % (spec['name'], len(e)))


if __name__ == '__main__':
    main()
