#!/usr/bin/env python3
"""Independent oracle for the PH3-DFP-LITERAL tests (ELEC-676, U3 D0).

Re-implements, straight from the IEEE 754-2008 decimal interchange-format
tables and the GCC x86-64 libbid (BID) storage layout, the pipeline

    C23 decimal floating constant string
      -> exact coefficient + decimal exponent
      -> one round-to-nearest-even to 7 / 16 / 34 digits
      -> BID encoding (32 / 64 / 128 bits)

so that the unit-test expectations of Tests/Unit/Impl/W2_LIT.lean and the
.expected files of tests/c/p3/dfp_literal have a source that is independent
of the Lean module under test.  Only Python integers are used; no libc,
__int128 or decimal-float library dependency.

BID storage layout, GCC x86_64 libbid, finite values (s = sign bit):

  width  p   bias  emax  ebits  small encoding
  bid32   7  101    96     8    exp = bits 30..23, coeff = bits 22..0   (< 2^23)
  bid64  16  398   384    10    exp = bits 62..53, coeff = bits 52..0   (< 2^53)
  bid128 34  113*  6144   14    exp = bits 126..113, coeff = bits 112..0 (< 2^113)

  (*bid128 bias is 6176; the 14-bit exponent field sits at bits 126..113.)

  Large-coefficient encoding (coefficient >= 2^shift_s): the top two bits
  of the combination field become 11, the exponent field moves down two
  bits and the coefficient gains an implicit 2^shift_s:

    bid32:  bits 30..29 = 11, exp = bits 28..21, coeff = 2^23 + bits 22..0
    bid64:  bits 63..62 = 11, exp = bits 62..52, coeff = 2^53 + bits 51..0
    bid128: bits 127..126 = 11, exp = bits 126..114, coeff = 2^113 + bits 111..0

  For bid128 the fields live in the high word; the low word holds the
  trailing 64 coefficient bits.

Usage: python3 scripts/p3/dfp_literal_oracle.py <command> ...
  selftest                  check built-in GCC-validated vectors
  enc <32|64|128> <lit>     print the BID pattern of one literal
  gen-expected [PATH...]    (re)generate .expected files for the C tests
  gcc [PATH...]             recompile the C tests with gcc and diff
"""
import argparse
import glob
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# width -> (p, bias, emax, ebits, shift_s)
PARAMS = {
    32: (7, 101, 96, 8, 23),
    64: (16, 398, 384, 10, 53),
    128: (34, 6176, 6144, 14, 113),
}

INEXACT, UNDERFLOW, OVERFLOW = 1, 2, 4


def parse_literal(text, width):
    """Parse the value part of a C23 decimal floating constant (sign, digits,
    decimal point, exponent; digit separators already removed by the caller).
    Returns (sign, coeff, exp10) with value = sign*coeff*10^exp10."""
    m = re.fullmatch(r"([+-]?)(?:(\d+)(?:\.(\d*))?|\.(\d+))(?:[eE]([+-]?\d+))?", text)
    if not m:
        raise ValueError("bad literal %r" % text)
    sign = 1 if m.group(1) == "-" else 0
    ip = m.group(2) or ""
    fp = m.group(3) if m.group(3) is not None else (m.group(4) or "")
    if not ip and not fp:
        raise ValueError("no digits in %r" % text)
    exp = int(m.group(5)) if m.group(5) else 0
    digits = ip + fp
    coeff = int(digits) if digits.strip("0") else 0
    return sign, coeff, exp - len(fp)


def ndig(n):
    return len(str(n)) if n else 1


def pack(w, sign, m, e):
    """Low-level BID pack of a canonical coefficient m (0 = zero, else
    10^(p-1) <= m < 10^p after the caller's rounding) and quantum exponent e.
    Returns (hi, lo); lo is 0 for w < 128."""
    sb = sign << (63 if w == 128 else w - 1)
    p, bias, emax, ebits, shift_s = PARAMS[w]
    E = e + bias
    if m == 0:
        if w == 32:
            return sb | (E << 23), 0
        if w == 64:
            return sb | (E << 53), 0
        return sb | (E << 49), 0
    # the small encoding is illegal once the exponent field's top two bits
    # would read 11 (that pattern marks the large-coefficient encoding):
    # scale the coefficient by 10 until the field fits
    lim = 3 << (ebits - 2)
    pmin = 10 ** (p - 1)
    while E >= lim and m < pmin:
        m *= 10
        E -= 1
    if w == 32:
        if m < (1 << 23):
            return sb | (E << 23) | m, 0
        return sb | 0x60000000 | (E << 21) | (m - (1 << 23)), 0
    if w == 64:
        if m < (1 << 53):
            return sb | (E << 53) | m, 0
        return sb | (3 << 61) | (E << 51) | (m - (1 << 53)), 0
    # bid128
    if m < (1 << 113):
        return sb | (E << 49) | ((m >> 64) & ((1 << 49) - 1)), m & ((1 << 64) - 1)
    hi = sb | (3 << 61) | (E << 47) | (((m - (1 << 113)) >> 64) & ((1 << 47) - 1))
    return hi, (m - (1 << 113)) & ((1 << 64) - 1)


def encode(w, sign, coeff, exp):
    """Round sign*coeff*10^exp to width w (one round-half-even) and encode.
    Returns (hi, lo, flags)."""
    p, bias, emax, ebits, shift_s = PARAMS[w]
    top = emax - (p - 1)
    if coeff == 0:
        e = min(max(exp, -bias), top)
        return (*pack(w, sign, 0, e), 0)
    flags = 0
    adj = exp + ndig(coeff) - 1
    if adj - (p - 1) > emax:
        return inf_pattern(w, sign), 0, INEXACT | OVERFLOW
    et = max(exp, adj - (p - 1), -bias)
    if et - exp > ndig(coeff):
        # 10^k would dwarf the coefficient: quotient 0, remainder below half.
        return zero_pattern(w, sign, et), 0, INEXACT | UNDERFLOW
    q, inexact = coeff, False
    if et > exp:
        pk = 10 ** (et - exp)
        q, r = divmod(coeff, pk)
        inexact = r != 0
        if inexact:
            flags |= INEXACT
            half = pk // 2
            if r > half or (r == half and q % 2 == 1):
                q += 1
                if q == 10 ** p:
                    q = 10 ** (p - 1)
                    et += 1
    if q == 0:
        return (*pack(w, sign, 0, et), flags | UNDERFLOW)
    adj2 = et + ndig(q) - 1
    if adj2 > emax:
        return inf_pattern(w, sign), 0, flags | INEXACT | OVERFLOW
    if inexact and adj2 < 1 - emax:
        flags |= UNDERFLOW
    return (*pack(w, sign, q, et), flags)


def zero_pattern(w, sign, e):
    p, bias, emax, ebits, shift_s = PARAMS[w]
    return pack(w, sign, 0, min(max(e, -bias), top_of(w)))[0]


def top_of(w):
    p, bias, emax, ebits, shift_s = PARAMS[w]
    return emax - (p - 1)


def inf_pattern(w, sign):
    sb = sign << (63 if w == 128 else w - 1)
    return sb | (0x78000000 if w == 32 else 0x7800000000000000)


def fmt(bits, lo, w):
    """Hex string as the C tests print it: object bytes, big-endian display."""
    if w == 32:
        b = struct.pack("<I", bits & 0xFFFFFFFF)
    elif w == 64:
        b = struct.pack("<Q", bits & 0xFFFFFFFFFFFFFFFF)
    else:
        b = struct.pack("<Q", lo & 0xFFFFFFFFFFFFFFFF) + \
            struct.pack("<Q", bits & 0xFFFFFFFFFFFFFFFF)
    return b.hex()


# --------------------------------------------------------------- selftest --

# Vectors validated against GCC 13 x86-64 libbid by ELEC-669's accepted
# dfp_rt suite (tests/c/p3/dfp_rt/dfp16_encode.expected), plus literal
# encodings that follow from the IEEE 754-2008 BID tables.
VECTORS = [
    (32, 0, 1234567, -3, 0x3112D687, 0),
    (32, 1, 1234568, 1, 0xB312D688, 0),
    (32, 0, 0, 0, 0x32800000, 0),
    (64, 0, 1, -398, 0x0000000000000001, 0),
    (64, 0, 1, 384, 0x5FE38D7EA4C68000, 0),
    # GCC 13 measured (gcc676/*.gcc13.out, -O0):
    (32, 0, 9999999, 90, 0x77F8967F, 0),          # 9999999e90df, large coeff
    (64, 0, 9999999999999999, 0, 0x6C7386F26FC0FFFF, 0),   # 9999999999999999e0dd
    (64, 0, 9999999999999999, 369, 0x77FB86F26FC0FFFF, 0), # max finite dd
    (64, 1, 9999999999999999, 369, 0xF7FB86F26FC0FFFF, 0), # -max finite dd
    (64, 0, 99999999999999999, 0, 0x32038D7EA4C68000, 0),  # 17 nines: carry -> large coeff
    (64, 1, 99999999999999999, 0, 0xB2038D7EA4C68000, 0),  # -17 nines
]

KNOWN_LITS = [
    ("1.0df", 0x3200000A), ("1.00df", 0x31800064), ("1.000df", 0x310003E8),
    ("0.0df", 0x32000000), ("-0.0df", 0xB2000000), ("1.5df", 0x3200000F),
    ("1.0dd", 0x31A000000000000A), ("1.00dd", 0x3180000000000000 + 0x64),
    ("0.0dd", 0x31A0000000000000),
]


def enc_lit(lit):
    """Full pipeline for a literal spelling with its C23 suffix df/dd/dl.
    Returns (hi, lo)."""
    body, suf = lit[:-2], lit[-2:].lower()
    if suf not in ("df", "dd", "dl"):
        raise ValueError("bad suffix in %r" % lit)
    w = {"df": 32, "dd": 64, "dl": 128}[suf]
    sign, coeff, exp10 = parse_literal(body, w)
    hi, lo, _ = encode(w, sign, coeff, exp10)
    return hi, lo


def cmd_selftest():
    bad = 0
    for w, sign, coeff, exp, want_hi, want_lo in VECTORS:
        hi, lo, flags = encode(w, sign, coeff, exp)
        if (hi, lo) != (want_hi, want_lo):
            print("FAIL w%d s=%d c=%d e=%d: got %s/%s want %s/%s" %
                  (w, sign, coeff, exp, hex(hi), hex(lo), hex(want_hi), hex(want_lo)))
            bad += 1
    for lit, want in KNOWN_LITS:
        hi, lo = enc_lit(lit)
        got = (hi << 64) | lo if lit.endswith("dl") else hi
        if got != want:
            print("FAIL %s: got %s want %s" % (lit, hex(got), hex(want)))
            bad += 1
    print(json.dumps({"checks": len(VECTORS) + len(KNOWN_LITS), "bad": bad,
                      "ok": bad == 0}))
    return 1 if bad else 0


# ----------------------------------------------------------- C test driver --

SHOW_RE = re.compile(r'\bshow(32|64|128)\s*\(\s*"([^"]+)"\s*,\s*(.*?)\s*\)\s*;')


def expected_of_source(path):
    """Compute the expected stdout of one C test from its showNN calls."""
    src = open(path).read()
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    out = []
    for m in SHOW_RE.finditer(src):
        w, tag, arg = int(m.group(1)), m.group(2), m.group(3).strip()
        # the C source spells a real decimal floating constant (suffix df/dd/dl,
        # digit separators); keep only the value part for parse_literal
        arg = arg.replace("'", "")
        if len(arg) >= 2 and arg[-2:].lower() in ("df", "dd", "dl"):
            arg = arg[:-2]
        sign, coeff, exp10 = parse_literal(arg, w)
        hi, lo, _ = encode(w, sign, coeff, exp10)
        out.append("%s %s" % (tag, fmt(hi, lo, w)))
    return out


def cmd_gen_expected(paths):
    files = sorted(paths) if paths else sorted(
        glob.glob(os.path.join(ROOT, "tests", "c", "p3", "dfp_literal", "*.c")))
    touched = 0
    for f in files:
        lines = expected_of_source(f)
        if not lines:
            print("%s: no showNN calls; skipped" % os.path.basename(f))
            continue
        want = "".join(l + "\n" for l in lines)
        exp = f[:-2] + ".expected"
        have = open(exp).read() if os.path.exists(exp) else None
        if have != want:
            open(exp, "w").write(want)
            print("%s: %s" % (os.path.basename(exp), "updated" if have else "written"))
            touched += 1
    print(json.dumps({"tests": len(files), "updated": touched, "ok": True}))
    return 0


def cmd_gcc(paths):
    def which(x):
        for d in os.environ.get("PATH", "").split(os.pathsep):
            p = os.path.join(d, x)
            if os.path.isfile(p) and os.access(p, os.X_OK):
                return p
        return None
    if which("gcc") is None:
        print("gcc not installed; nothing to do")
        return 0
    files = sorted(paths) if paths else sorted(
        glob.glob(os.path.join(ROOT, "tests", "c", "p3", "dfp_literal", "*.c")))
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        for f in files:
            if not os.path.exists(f[:-2] + ".expected"):
                continue
            exe = os.path.join(tmp, os.path.basename(f) + ".exe")
            r = subprocess.run(["gcc", "-std=c2x", "-w", "-no-pie", f, "-o", exe],
                               capture_output=True, text=True)
            if r.returncode != 0:
                print("%s: gcc failed\n%s" % (os.path.basename(f), r.stderr[-800:]))
                bad += 1
                continue
            run = subprocess.run([exe], capture_output=True, text=True, timeout=20)
            want = open(f[:-2] + ".expected").read()
            if run.stdout != want:
                print("%s: MISMATCH\n--- expected ---\n%s--- got ---\n%s" %
                      (os.path.basename(f), want, run.stdout))
                bad += 1
    print(json.dumps({"tests": len(files), "bad": bad, "ok": bad == 0}))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd")
    sub.add_parser("selftest")
    e = sub.add_parser("enc")
    e.add_argument("width", choices=["32", "64", "128"])
    e.add_argument("literal")
    g = sub.add_parser("gen-expected")
    g.add_argument("paths", nargs="*")
    c = sub.add_parser("gcc")
    c.add_argument("paths", nargs="*")
    a = ap.parse_args()
    if a.cmd == "selftest":
        sys.exit(cmd_selftest())
    if a.cmd == "enc":
        hi, lo = enc_lit(a.literal)
        print(fmt(hi, lo, {"df": 32, "dd": 64, "dl": 128}[a.literal[-2:].lower()]))
    elif a.cmd == "gen-expected":
        sys.exit(cmd_gen_expected(a.paths))
    elif a.cmd == "gcc":
        sys.exit(cmd_gcc(a.paths))
    else:
        ap.print_help()


if __name__ == "__main__":
    main()
