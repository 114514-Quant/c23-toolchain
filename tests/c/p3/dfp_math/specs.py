"""Test-file specs for gen_expected.py (ELEC-691 PH3-DFP-MATH)."""

MODES = [0, 1, 2, 3]

PAIRS64 = [
    ('0', '0'), ('0', '-0'), ('-0', '-0'), ('1', '1'), ('1', '-1'),
    ('2.5', '-2.5'), ('0.1', '0.2'), ('1e6', '1e-6'),
    ('9.999999999999999e384', '1e384'),
    ('9.999999999999999e384', '9.999999999999999e384'),
    ('1e-383', '1e-398'), ('1e-398', '10'), ('1', '-1e-398'),
    ('inf', '1'), ('-inf', 'inf'), ('1', '0'), ('1', '-0'),
    ('nan', '1'), ('snan:0x1', '2'), ('1', 'nan:0x5'), ('1e-398', '1e-398'),
]

PAIRS32 = [
    ('0', '0'), ('0', '-0'), ('1', '1'), ('1', '-1'), ('2.5', '-2.5'),
    ('0.1', '0.2'), ('1e6', '1e-6'), ('9.999999e96', '1e96'),
    ('9.999999e96', '9.999999e96'), ('1e-95', '1e-101'),
    ('1e-101', '10'), ('inf', '1'), ('-inf', 'inf'), ('1', '0'),
    ('nan', '1'), ('1', 'nan:0x5'), ('snan:0x1', '2'),
]

PAIRS128 = [
    ('0', '0'), ('0', '-0'), ('1', '1'), ('1', '-1'), ('2.5', '-2.5'),
    ('0.1', '0.3'), ('1e6', '1e-6'),
    ('9.999999999999999999999999999999999e6144', '1e6144'),
    ('1e-6143', '1e-6176'), ('1e-6176', '10'), ('inf', '1'), ('1', '0'),
        ('nan', '1'), ('snan:0x1', '2'),
]

TRIPLES64 = [
    ('2.5', '2.5', '1'), ('2.5', '-2.5', '1'), ('0.1', '0.1', '0.1'),
    ('1e-300', '1e-100', '1e-100'), ('1e300', '1e100', '1e300'),
    ('0', '0', '1'), ('0', '0', '-0'), ('inf', '1', '1'),
    ('nan', '1', '0'), ('1', '1', 'nan:0x5'), ('snan:0x1', '1', '1'),
    ('1e-398', '1', '1e-398'), ('1e-398', '0.5', '1e-398'),
    ('-1', '1', '-1'),
    ('0e-7', '546081651e-16', '559156771792e-9'),
    ('0e-9', '-51e-15', '0.00'),
]

SQRT64 = ['0', '-0', '1', '4', '2', '0.25', '1e384', '1e-384', '1e-398',
          'inf', '-inf', 'nan', '-1', 'snan:0x1', '9.999999999999999e383',
          '16e14', '9e-398', '0e-5']

ROUND64 = ['0.5', '-0.5', '1.5', '-1.5', '2.5', '-2.5', '0.1', '-0.1',
           '0.7', '-0.7', '1e6', '-1e-398', 'inf', '-inf', 'nan',
           'snan:0x1', '0', '-0', '1', '-1', '0.3', '-0.3',
           '0.013345', '17.2', '-0.4', '1.2', '-9.374519']

EXP64 = ['0', '-0', '1', '10', '0.1', '1e-398', '1e384',
         '9.999999999999999e383', 'inf', '-inf', 'nan', 'snan:0x1',
         '1.5', '-2.5', '1e-383', '-0e-7', '-0e19',
         '9999999999999999e-398']

QUANT64 = ['1', '1.0', '1.00', '0.1', '-0.1', '1e6', '1e-6', 'inf',
           '-inf', 'nan', '0', '-0', '9.999999999999999e383', '1e-398',
           '92826e-12', '-0e3', '0e-5']

TOTALPAIRS64 = [
    ('0', '-0'), ('-0', '0'), ('0', '0'), ('-0', '-0'), ('1', '-1'),
    ('-1', '1'), ('inf', '-inf'), ('-inf', 'inf'), ('nan:0x1', 'nan:0x2'),
    ('-nan:0x1', '-nan:0x2'), ('snan:0x1', 'nan:0x1'), ('1', 'nan'),
    ('nan', 'inf'), ('-inf', '-1'), ('1e-398', '1e-397'), ('1', '1.0'),
    ('-1', '-1.0'), ('1.0', '1'), ('inf', 'nan'), ('-nan:0x2', '-nan:0x1'),
    ('0', '0e-5'), ('-0', '-0e3'),
]

PAYLOAD64 = ['0', '1', '15', '1e14', '999999999999999',
             '1e15', '1234567890123456', '-1', '0.5', '1.5', 'inf', 'nan']

NANSTR64 = ['0x0', '0x1', '0xf', '0x1f', '0x123456789abcdef',
            '0x123456789abcdef1', '1234567890123456', '12abc', '',
            '0x', '123456789012345']

ARITH64 = dict(
    name='dm_arith64', bits=64,
    groups=[('add_m%d' % m, 'arith', '+', PAIRS64, m) for m in MODES] +
           [('sub_m%d' % m, 'arith', '-', PAIRS64, m) for m in MODES] +
           [('mul_m%d' % m, 'arith', '*', PAIRS64, m) for m in MODES] +
           [('div_m%d' % m, 'arith', '/', PAIRS64, m) for m in MODES])

ARITH32 = dict(
    name='dm_arith32', bits=32,
    groups=[('add_m%d' % m, 'arith', '+', PAIRS32, m) for m in MODES] +
           [('sub_m%d' % m, 'arith', '-', PAIRS32, m) for m in MODES] +
           [('mul_m%d' % m, 'arith', '*', PAIRS32, m) for m in MODES] +
           [('div_m%d' % m, 'arith', '/', PAIRS32, m) for m in MODES])

ARITH128 = dict(
    name='dm_arith128', bits=128,
    groups=[('add_m%d' % m, 'arith', '+', PAIRS128, m) for m in MODES] +
           [('sub_m%d' % m, 'arith', '-', PAIRS128, m) for m in MODES] +
           [('mul_m%d' % m, 'arith', '*', PAIRS128, m) for m in MODES] +
           [('div_m%d' % m, 'arith', '/', PAIRS128, m) for m in MODES])

FMA64 = dict(
    name='dm_fma64', bits=64,
    groups=[('fma_m%d' % m, 'fma', (), TRIPLES64, m) for m in MODES])

SQRT64 = dict(
    name='dm_sqrt64', bits=64,
    groups=[('sqrt_m%d' % m, 'call1', 'sqrtd', SQRT64, m) for m in MODES])

ROUND64F = dict(
    name='dm_round64', bits=64,
    groups=[('ceil', 'rint', 0, ROUND64, None),
            ('floor', 'rint', 1, ROUND64, None),
            ('trunc', 'rint', 2, ROUND64, None),
            ('round', 'rint', 3, ROUND64, None),
            ('roundeven', 'rint', 4, ROUND64, None)] +
           [('rint_m%d' % m, 'rint', 5, ROUND64, m) for m in MODES] +
           [('nearbyint_m%d' % m, 'rint', 6, ROUND64, m) for m in MODES])

TOLL64 = dict(
    name='dm_toll64', bits=64,
    groups=[('lrint_m%d' % m, 'toll', ('lrintd', 'cur'), ROUND64, m)
            for m in MODES] +
           [('llrint_m%d' % m, 'toll', ('llrintd', 'cur'), ROUND64, m)
            for m in MODES] +
           [('lround', 'toll', ('lroundd', 4), ROUND64, None),
            ('llround', 'toll', ('llroundd', 4), ROUND64, None)])

QUANT64F = dict(
    name='dm_quant64', bits=64,
    groups=[('quantum', 'call1', 'quantumd', QUANT64, None),
            ('samequantum', 'int2', 'samequantumd',
             [(a, b) for a in QUANT64
              for b in ('1', '1.0', '1e-5', 'inf', 'nan')], None)] +
           [('quantize_m%d' % m, 'call2', ('quantized', None),
             [(a, b) for a in QUANT64
              for b in ('1', '1.0', '0.1', '1e-5', '1e6', 'inf', 'nan')], m)
            for m in MODES] +
           [('llquantexp', 'int1', ('llquantexpd', 'long long', '%lld'),
             QUANT64, None)])

EXP64F = dict(
    name='dm_exp64', bits=64,
    groups=[('ilogb', 'int1', ('ilogbd', 'int', '%d'), EXP64, None),
            ('logb', 'call1', 'logbd', EXP64, None),
            ('frexp', 'frexp', (), EXP64, None),
            ('ldexp_up', 'ldexp', 1, EXP64, None),
            ('ldexp_dn', 'ldexp', -1, EXP64, None),
            ('scalbn', 'scalbn', 16, EXP64, None),
            ('scalbln', 'scalbln', -398, EXP64, None),
            ('scalbn402', 'scalbn', 402, EXP64, None),
            ('scalbnm242', 'scalbn', -242, EXP64, None)])

MINMAX64 = dict(
    name='dm_minmax64', bits=64,
    groups=[('fmax', 'call2', ('fmaxd', 0), PAIRS64, None),
            ('fmin', 'call2', ('fmind', 1), PAIRS64, None),
            ('fmaximum', 'call2', ('fmaximumd', 2), PAIRS64, None),
            ('fminimum', 'call2', ('fminimumd', 3), PAIRS64, None),
            ('fmaximum_mag', 'call2', ('fmaximum_magd', 4), PAIRS64, None),
            ('fminimum_mag', 'call2', ('fminimum_magd', 5), PAIRS64, None),
            ('fmaximum_num', 'call2', ('fmaximum_numd', 6), PAIRS64, None),
            ('fminimum_num', 'call2', ('fminimum_numd', 7), PAIRS64, None),
            ('fmaximum_mag_num', 'call2', ('fmaximum_mag_numd', 8),
             PAIRS64, None),
            ('fminimum_mag_num', 'call2', ('fminimum_mag_numd', 9),
             PAIRS64, None)])

MISC64 = dict(
    name='dm_misc64', bits=64,
    groups=[('copysign', 'call2', ('copysignd', None), PAIRS64, None),
            ('fdim', 'call2', ('fdimd', None), PAIRS64, None),
            ('nextafter', 'call2', ('nextafterd', None), PAIRS64, None),
            ('nextup', 'nstep', 'nextupd', EXP64, None),
            ('nextdown', 'nstep', 'nextdownd', EXP64, None)])

TOTAL64 = dict(
    name='dm_total64', bits=64,
    groups=[('totalorder', 'int2', 'totalorderd', TOTALPAIRS64, None),
            ('totalordermag', 'int2', 'totalordermagd', TOTALPAIRS64, None),
            ('canonicalize', 'canon', (), EXP64, None),
            ('getpayload', 'getp', (), PAYLOAD64, None),
            ('setpayload', 'setp', 0, PAYLOAD64, None),
            ('setpayloadsig', 'setp', 1, PAYLOAD64, None)])

NAN64F = dict(
    name='dm_nan64', bits=64,
    groups=[('nanstr', 'nan', (), NANSTR64, None)])

SQRT128 = [
    '0', '-0', '1', '4', '9', '16e14', '2', '0.25', '1e6144',
    '1e-6143', '0e-5', '1e-6176', 'inf', '-inf', 'nan', 'snan:0x1',
    '-1', '9.999999999999999999999999999999999e6144', '-0e3'
]

ENC64 = [
    '0', '-0', '0e-5', '0e369', '1', '-1', '1.0', '1.00', '1e-398',
    '9999999999999999e369', '-9999999999999999e369',
    '1234567890123456', '9.999999999999999e384', '1e369', '1e-383',
    '5', '-2.5', '0.1', '100', '1234567890123457',
    '9999999999999998', '-1234567890123456', '1e-100', '3.14159',
    '-0e3', '17'
]

DEC64 = [
    '2238000000000001', 'a238000000000000', '77fcff3fcff3fcff',
    '263934b9c1e28e56', '0000000000000001', 'f800000000000000',
    '7800000000000000', 'b800000000000000', '0390000000000005',
    '41700000000023bc', '03b8000000000002', '4374000000000009',
    '801863462f085473', 'a1700000000ec853', '01780000005d1ca0',
    '80b00062efb0ab44', '00b800449bd21892', '019c000113196921',
    '8299bf29dda52de0', '41bc00000049e4c5', 'a21000000212f692',
    '80e4000001bc3df0', 'cbca93c6b5e4209f', '007af2b1ba2a0418',
    '75a083da69491dcb', '1f86d77eba9fd9f5', '828c971c75740eb2',
    '8b700ccbf2655118', 'a23c000000000000'
]

ENC128 = [
    '0', '-0', '0e-5', '0e6111', '1', '-1', '1.0', '1.00', '1e-6176',
    '-1e-6176', '9999999999999999999999999999999999e6111',
    '-9999999999999999999999999999999999e6111',
    '1234567890123456789012345678901234',
    '9.999999999999999999999999999999999e6144', '1e6111', '1e-6143',
    '5', '-2.5', '0.1', '100', '3.14159', '-0e3', '17',
    '1234567890123456789012345678901235'
]

DEC128 = [
    '22080000000000000000000000000001',
    'a2080000000000000000000000000001',
    'a2080000000000000000000000000000',
    '78000000000000000000000000000000',
    'f8000000000000000000000000000000',
    '77ffcff3fcff3fcff3fcff3fcff3fcff',
    '00000000000000000000000000000001',
    '2608134b9c1e28e56f3c127177823534',
    '43ffc000000000000000000000000001',
    'a207c000000000000000000000000025',
    '6f669ed0c86787e50b7c9bc9d747c6c5',
    'a209c000000000000000000000000000',
    'b5f538f331a39f7fda361ad10d6a4c14',
    '85fe0946c91a43e99e99277eac9b2deb',
    'c1204000000000000000000000000000',
    '02fc735cee422295517ba09efe205923',
    '40668000000000000000000000000000',
    '7159a0f6781ae42158eb90853566fc72',
    '2209c000000000000000000000000000',
    '92ab6d6c9733f5110643067a73d25a1d',
    '22094000000000000000000000000000',
    '46c00bdd018310639ff1cc44abf8d477',
    '57a80b9ccf61e467c42e1636be298bd6',
    'd1a11880b3aeb1f05c6c3aebd57eeb0a',
    '76a30711d94c855768f6d09e0049d77c'
]

SQRT128F = dict(
    name='dm_sqrt128', bits=128,
    groups=[('sqrt128_m%d' % m, 'call1', 'sqrtd', SQRT128, m) for m in MODES])

ENCDEC64 = dict(
    name='dm_encdec64', bits=64,
    groups=[('enc64', 'encdec', 'enc', ENC64, None),
    ('dec64', 'encdec', 'dec', DEC64, None)])

ENCDEC128 = dict(
    name='dm_encdec128', bits=128,
    groups=[('enc128', 'encdec', 'enc', ENC128, None),
    ('dec128', 'encdec', 'dec', DEC128, None)])

SPECS = [ARITH64, ARITH32, ARITH128, FMA64, SQRT64, ROUND64F, TOLL64,
         QUANT64F, EXP64F, MINMAX64, MISC64, TOTAL64, NAN64F,
         SQRT128F, ENCDEC64, ENCDEC128]
