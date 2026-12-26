#!/usr/bin/env python3
"""Generates the .c test programs of this suite (ELEC-762, PH3-DFPFIX).

Run from anywhere: python3 tests/c/p3/dfp_trans_fix/gen_tests.py
"""
import os

D = os.path.dirname(os.path.abspath(__file__))

HDR = """// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

"""

HDRM = """// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <fenv.h>
#include <math.h>
#include <string.h>
#include "fix_util.h"

"""


def arr(name, vals):
    name = "a_" + name	# avoid clashing with math.h function names
    lines = []
    for i in range(0, len(vals), 3):
        lines.append("\t" + ", ".join('"%s"' % v for v in vals[i:i + 3]) + ",")
    return "static const char *const %s[] = {\n%s\n};\n" % (
        name, "\n".join(lines))


def loop(name, cases):
    name = "a_" + name
    s = "\tfor (unsigned i = 0; i < sizeof %s / sizeof %s[0]; i++) {\n" % (
        name, name)
    for macro, fn in cases:
        s += "\t\t%s(%s, %s[i]);\n" % (macro, fn, name)
    return s + "\t}\n"


def write(name, title, arrays, loops, hdr=HDR):
    out = "/* %s */\n\n" % title + hdr
    for a in arrays:
        out += arr(*a) + "\n"
    out += "int main(void)\n{\n"
    for l in loops:
        out += loop(*l)
    out += "\treturn 0;\n}\n"
    with open(os.path.join(D, name), "w") as fh:
        fh.write(out)


w = write

U = {32: "CASE1_32", 64: "CASE1_64", 128: "CASE1_128"}
B = {32: "CASE2_32", 64: "CASE2_64", 128: "CASE2_128"}
N = {32: "CASEN_32", 64: "CASEN_64", 128: "CASEN_128"}


def uni(fn):
    return [(U[w], fn) for w in (32, 64, 128)]


def bin(fn):
    return [(B[w], fn) for w in (32, 64, 128)]


def itn(fn):
    return [(N[w], fn) for w in (32, 64, 128)]


# 1 -- exp overflow (ELEC-762 bug 1: these hung before the fix)
w("dfp01_exp_ovf.c",
  "expd overflow: results beyond every finite value of the width\n"
  "(ELEC-762 bug 1 -- the large arguments used to hang in the\n"
  "range reduction).",
  [("d32", ["6e17", "6.5e17", "7e17", "1e96"]),
   ("d64", ["6e17", "6.5e17", "7e17", "1e300"]),
   ("d128", ["6e17", "6.5e17", "7e17", "1e6000"])],
  [("d32", uni("exp")), ("d64", uni("exp")), ("d128", uni("exp"))])

# 2 -- exp underflow
w("dfp02_exp_under.c",
  "expd underflow: large negative arguments underflow to +0 with\n"
  "FE_UNDERFLOW | FE_INEXACT and ERANGE (ELEC-762 bug 1).",
  [("d32", ["-6e17", "-6.5e17", "-7e17", "-1e96"]),
   ("d64", ["-6e17", "-6.5e17", "-7e17", "-1e300"]),
   ("d128", ["-6e17", "-6.5e17", "-6.9e17", "-7e17", "-1e6000"])],
  [("d32", uni("exp")), ("d64", uni("exp")), ("d128", uni("exp"))])

# 3 -- exp at the overflow / underflow boundaries of all three widths
w("dfp03_exp_bound.c",
  "expd across the overflow and underflow boundaries of every width.",
  [("vals", ["221", "222", "223", "884", "885", "886", "887",
           "14146", "14147", "14148", "14149",
           "-230", "-231", "-232", "-233",
           "-915", "-916", "-917", "-918",
           "-14223", "-14224", "-14225", "-14226"])],
  [("vals", uni("exp"))])

# 4 -- specials of the whole exp family
SPECIALS = ["0", "-0", "inf", "-inf", "nan"]
FAMS = ["exp", "expm1", "exp2", "exp10", "exp2m1", "exp10m1",
        "sinh", "cosh", "tanh"]
w("dfp04_exp_specials.c",
  "special values (zeros, infinities, NaN) of the exp family.",
  [("vals", SPECIALS)],
  [("vals", uni(fn)) for fn in FAMS])

# 5 -- expm1 family with large arguments
w("dfp06_expm1_big.c",
  "expm1 family: large arguments overflow or saturate to +-1.",
  [("expm1", ["1e18", "-1e18", "-1e96", "887", "-887", "-14180",
              "230", "-230"]),
   ("exp2m1", ["1e18", "-1e18", "887", "-887", "-14180", "230", "-230"]),
   ("exp10m1", ["1e18", "-1e18", "887", "-887", "-14180", "230", "-230"])],
  [(name, uni(name)) for name in ("expm1", "exp2m1", "exp10m1")])

# 6 -- sinh / cosh with large arguments
w("dfp07_sinh_cosh_big.c",
  "sinh / cosh: large arguments overflow to +-inf / +inf.",
  [("sinh", ["1e18", "-1e18", "6e17", "-6e17", "1e96", "-1e96",
             "230", "-230"]),
   ("cosh", ["1e18", "-1e18", "6e17", "-6e17", "1e96", "-1e96",
             "230", "-230"])],
  [(name, uni(name)) for name in ("sinh", "cosh")])

# 7 -- tanh saturates to +-1
w("dfp08_tanh_big.c",
  "tanh: large arguments saturate to +-1 (inexact cohort).",
  [("vals", ["1e18", "-1e18", "1e96", "-1e96", "230", "-230",
             "1", "-1", "0.5", "inf", "nan", "-inf"])],
  [("vals", uni("tanh"))])

def write_mode(name, title, cases):
    fns = []
    for fn, _ in cases:
        if fn not in fns:
            fns.append(fn)

    def chain(w):
        m = {32: "CASE1_32", 64: "CASE1_64", 128: "CASE1_128"}[w]
        out = ""
        for i, fn in enumerate(fns):
            kw = "if" if i == 0 else "else if"
            out += "\t\t%s (!strcmp(fn, \"%s\"))\n\t\t\t%s(%s, in);\n" % (
                kw, fn, m, fn)
        return out + "\t\telse\n\t\t\t%s(%s, in);\n" % (m, fns[-1])

    out = "/* %s */\n\n" % title + HDRM
    out += "static const struct {\n\tconst char *fn;\n\tconst char *in;\n} cases[] = {\n"
    for fn, v in cases:
        out += "\t{\"%s\", \"%s\"},\n" % (fn, v)
    out += "};\n\nstatic void run1(int w, const char *fn, const char *in)\n{\n"
    out += "\tif (w == 32) {\n" + chain(32)
    out += "\t} else if (w == 64) {\n" + chain(64) + "\t} else {\n"
    out += chain(128) + "\t}\n}\n\n"
    out += """int main(void)
{
\tstatic const int modes[] = {
\t\tFE_DEC_TONEAREST, FE_DEC_DOWNWARD, FE_DEC_UPWARD,
\t\tFE_DEC_TOWARDZERO, FE_DEC_TONEARESTFROMZERO,
\t};

\tfor (unsigned m = 0; m < sizeof modes / sizeof modes[0]; m++) {
\t\tprintf("mode %d %d\\n", m, __c23_fe_dec_setround(modes[m]));
\t\tfor (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
\t\t\trun1(32, cases[i].fn, cases[i].in);
\t\t\trun1(64, cases[i].fn, cases[i].in);
\t\t\trun1(128, cases[i].fn, cases[i].in);
\t\t}
\t}
\treturn 0;
}
"""
    with open(os.path.join(D, name), "w") as fh:
        fh.write(out)


# 8 -- rounding modes, overflow / underflow delivery
write_mode("dfp9_mode_ovf.c",
           "directed rounding: overflow and underflow delivery of the\n"
           "exp family under all five decimal rounding modes.",
           [("exp", "7e17"), ("exp", "1e96"), ("exp", "-7e17"),
            ("expm1", "1e18"), ("sinh", "1e18"), ("sinh", "-1e18"),
            ("cosh", "1e18")])

# 9 -- rounding modes, finite / subnormal results
write_mode("dfp10_mode_finite.c",
           "directed rounding: finite and subnormal results of the exp\n"
           "family under all five decimal rounding modes.",
           [("exp", "887"), ("exp", "-887"), ("exp", "-14180"),
            ("expm1", "-14180"), ("exp2", "400"), ("exp10", "300"),
            ("sinh", "230"), ("tanh", "230")])

# 10 -- rootn with negative n (ELEC-762 bug 2)
ROOTN_NEG = ["27|-1", "27|-3", "16|-2", "16|-4", "-8|-3", "1000000|-2",
             "10|-1", "1|-5", "-32|-5", "3|-1", "5|-1", "1000|-3",
             "-1000|-3", "0.25|-1", "0.5|-2", "100000000|-4", "-243|-5",
             "1000000000000000|-2", "2|-1", "8|-2", "-1|-3", "2|-2",
             "-2|-2", "27|3", "16|2", "-8|3", "100|2", "25|-2"]
w("dfp11_rootn_neg.c",
  "rootn with negative n: reciprocal roots (ELEC-762 bug 2 -- used\n"
  "to return +-1 because the negative exponent wrapped around).",
  [("rootn", ROOTN_NEG)],
  [("rootn", itn("rootn"))])

# 11 -- rootn specials (C23 F.10.4.10)
ROOTN_SPEC = ["0|-1", "0|-2", "-0|-1", "-0|-2", "0|0", "5|0", "0|2",
              "-0|2", "0|3", "0|1", "-0|1", "inf|-1", "-inf|-1",
              "-inf|-2", "inf|2", "inf|3", "-8|3", "-8|-3", "-27|-3",
              "-1|-3", "-1|-2", "1|-5", "nan|-1", "nan|2", "25|2"]
w("dfp12_rootn_specials.c",
  "rootn special values (C23 F.10.4.10): poles at +-0, domain\n"
  "errors for even n and negative x, n == 0.",
  [("rootn", ROOTN_SPEC)],
  [("rootn", itn("rootn"))])

# 12 -- rootn with extreme integer exponents
ROOTN_EXT = ["27|-2147483648", "8|2147483647", "2|-2147483648",
             "10|2147483647", "4|2147483647", "27|2147483647",
             "8|-2147483648", "1000000|-2147483648", "-1|2147483647",
             "2|2147483647", "2|5000000000", "8|-5000000000",
             "27|5000000000", "4|5000000000", "-1|5000000001"]
w("dfp13_rootn_extreme.c",
  "rootn with extreme integer exponents (the exponent is a long\n"
  "long; values beyond 32 bits used to be truncated at the call\n"
  "site).",
  [("rootn", ROOTN_EXT)],
  [("rootn", itn("rootn"))])

# 13 -- pow / pown / compoundn with huge exponents
w("dfp14_pow_big.c",
  "pow / pown / compoundn: huge exponents overflow or underflow\n"
  "through exp(n*ln x).",
  [("pow", ["10|1e96", "2|1e18", "2|-1e18", "10|-1e96", "0.5|1e18",
            "0.5|-1e300", "1e96|2", "1e300|2", "1e300|1e300",
            "2|2147483647", "2|-2147483648", "0.5|2147483647"]),
   ("powr", ["2|1e18", "0.5|1e18", "1e300|2", "1e300|-2", "0.5|-1e300",
             "10|-1e96"]),
   ("pown", ["2|2147483647", "2|-2147483648", "0.5|2147483647",
             "10|2147483647", "-2|2147483647", "-2|-2147483648",
             "2|2147483648", "1.5|2147483647", "0.5|-2147483648",
             "2|65536", "2|65537", "0.5|65537", "10|65536",
             "0.999|2147483647"]),
   ("compoundn", ["2|2000000000000000000", "0.5|2000000000000000000",
                  "1.5|2000000000000000000", "0.75|2000000000000000000",
                  "2|-2000000000000000000", "0|-2000000000000000000",
                  "-1|2000000000000000000", "-1|-2000000000000000000",
                  "-2|2000000000000000000", "2|0"])],
  [("pow", bin("pow")), ("powr", bin("powr")),
   ("pown", itn("pown")), ("compoundn", itn("compoundn"))])

# 14 -- exp2 / exp10 at the width boundaries
w("dfp15_exp2_exp10_bound.c",
  "exp2 / exp10 at the overflow, underflow and subnormal boundaries\n"
  "of every width (exact powers of two and ten).",
  [("exp2", ["96", "97", "321", "322", "384", "385", "6144", "6145",
             "-101", "-102", "-383", "-384", "-398", "-399", "-6143",
             "-6144", "-6176", "-6177", "340", "-340", "1075", "1279",
             "-1075", "-1279", "-20410", "-20411", "-20500", "-20520"]),
   ("exp10", ["96", "97", "384", "385", "6144", "6145", "-101", "-102",
              "-383", "-384", "-398", "-399", "-6176", "-6177"])],
  [(name, uni(name)) for name in ("exp2", "exp10")])

# 15 -- compoundn domain (ELEC-762 bug 4: x < -1 was the only domain
# error; the x == -1 pole and the exact -0.1|1 case were wrong)
w("dfp16_compound_domain.c",
  "compoundn domain: (1+x)^n with x <= -1 (ELEC-762 bug 4 -- only\n"
  "x < -1 raised a domain error; x == -1 with n < 0 is a pole and\n"
  "x == -1 with n > 0 is an exact zero).",
  [("compoundn", ["0.5|2", "-0.1|1", "-0.1|3", "-0.999|2", "9|2",
                 "-0.5|0", "-1|0", "-1|1", "-1|5", "-1|-1", "-1|-5",
                 "-1.5|2", "-2|1", "-1.0000001|2", "-1e300|2",
                 "-1e300|3", "1|1000000"])],
  [("compoundn", itn("compoundn"))])

# 16 -- pow with a negative base and a huge integer exponent
# (ELEC-762 bug 5: the sign of the exact +-1 shortcut and of the
# overflow / underflow results followed |x|^y instead of x^n)
w("dfp17_pow_sign.c",
  "pow with a negative base and a huge integral exponent: the sign\n"
  "must follow the parity of the exponent (ELEC-762 bug 5 --\n"
  "powd64(-1, 1e6) used to come out as -1).",
  [("pow", ["-1|1e6", "-1|1000001", "-1|-1e6", "-1|0", "-10|-1e6",
            "-2|1e6", "-2|1000001", "-10|1e6", "-1.5|4", "-1.5|1e6",
            "-1.5|1000001", "-0.5|1e6", "-0.5|1000001", "-8|3",
            "-1e300|2", "-1e300|3", "-1e300|-2"]),
   ("pown", ["-1|1000000", "-1|1000001", "-1|-1000000", "-10|-1000000",
             "-2|1000000", "-2|1000001", "-0.5|1000000",
             "-0.5|1000001", "-1.5|1000000", "-1.5|1000001"])],
  [("pown", itn("pown")), ("pow", bin("pow"))])

# 17 -- trig with huge arguments (ELEC-762 bug 3: sind128 / cosd128 /
# tand128 hung near the D128 max exponent; the Payne-Hanek reduction
# must return the correct remainder)
w("dfp18_trig_big.c",
  "trig huge arguments: sind / cosd / tand at the top of every\n"
  "width's exponent range (ELEC-762 bug 3 -- the D128 cases hung in\n"
  "the range reduction).",
  [("trig", ["9.99e6144", "-9.99e6144", "1e6144", "9.99e6143"]),
   ("trig32", ["1e96", "-1e96", "9.999999e96"]),
   ("trig64", ["1e100", "-1e100", "1e300"])],
  [("trig32", [(U[32], f) for f in ("sin", "cos", "tan")]),
   ("trig64", [(U[64], f) for f in ("sin", "cos", "tan")]),
   ("trig", [(U[128], f) for f in ("sin", "cos", "tan")])])

# 18 -- erf / erfc / tgamma / sinh with huge arguments (ELEC-762 bug 3)
w("dfp19_erf_gamma_big.c",
  "erf / erfc / tgamma / lgamma / sinh with huge arguments: erf\n"
  "saturates to 1, erfc underflows to 0, the gamma functions and\n"
  "sinh overflow to inf (these used to hang).",
  [("erf", ["1e10", "1e96", "1e6000"]),
   ("erfc", ["1e10", "1e96", "1e6000"]),
   ("lgamma", ["1e10", "1e300", "1e6000"]),
   ("tgamma", ["1e10", "9.999999e96", "1e300", "1e6000"]),
   ("sinh", ["1e300", "1e6000"])],
  [("erf", uni("erf")), ("erfc", uni("erfc")),
   ("lgamma", uni("lgamma")), ("tgamma", uni("tgamma")),
   ("sinh", uni("sinh"))])

# 19 -- flag fixes (ELEC-762 bug 6)
w("dfp20_flags.c",
  "flag delivery: cospid of a tiny x is inexact, hypotd of a tiny\n"
  "x is inexact, powr(x, 0) is exact, lgammad(+-inf) raises no\n"
  "flags (ELEC-762 bug 6).",
  [("cospi", ["1e-95", "1e-300", "1e-3000", "0.5", "1", "2"]),
   ("sinpi", ["1e-95", "1e-300", "1e-3000", "0.5", "1", "-1"]),
   ("hypot", ["1e-95|2", "1e-95|1", "1e-6000|2", "3|4", "1e300|1e300"]),
   ("lgamma", ["inf", "-inf", "1", "2", "0.5"]),
   ("powr", ["2|0", "0.5|0", "1e300|0", "2|1", "2|0.5"])],
  [("cospi", uni("cospi")), ("sinpi", uni("sinpi")),
   ("hypot", bin("hypot")), ("lgamma", uni("lgamma")),
   ("powr", bin("powr"))])

print("wrote", len(os.listdir(D)), "entries")
