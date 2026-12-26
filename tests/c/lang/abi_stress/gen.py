#!/usr/bin/env python3
"""ABI stress test generator for task W1-T-ABI-STRESS (pure standard library).

Systematically generates C tests that exercise the System V AMD64 ABI for
aggregates: for every struct size 1..40 bytes it constructs up to four
member combinations from {char, short, int, long, float, double} (pure
integer, pure floating and mixed shapes) and emits one test per shape that

  * returns the struct by value from a builder function,
  * passes the struct by value mixed with 7 further integer arguments
    (plus scalar float/double arguments for floating shapes),
  * passes the struct through variadic arguments and reads it back with
    va_arg,
  * prints sizeof/offsetof, the member values of three instances and
    deterministic checksums of every call.

Floating members are printed as integers ((int)(v * 8)); all values used are
exactly representable in binary floating point, so the output is identical
under every conforming LP64 compiler.

Expected outputs are produced with the same clang oracle command that
scripts/validate_tests.py uses (Lean's bundled clang + tests/oracle_rt).

Usage:
    python3 tests/c/lang/abi_stress/gen.py [--out DIR] [--shapes-only]
"""
from __future__ import annotations

import argparse
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]  # .../tests/c/lang/abi_stress -> repository root
sys.path.insert(0, str(ROOT / "scripts"))

# member letter -> (C type, size, alignment); LP64 / SysV AMD64
TYPES = {
    "c": ("char", 1, 1),
    "s": ("short", 2, 2),
    "i": ("int", 4, 4),
    "l": ("long", 8, 8),
    "f": ("float", 4, 4),
    "d": ("double", 8, 8),
}
SIZES = range(1, 41)      # struct sizes to cover, in bytes
INT_KINDS = "csil"        # integer-class member letters
FP_KINDS = "fd"           # floating-point member letters

# exactly representable in binary32/binary64; x8 is an exact integer
FPOOL = ["0.5", "-1.5", "2.25", "-0.75", "3.25", "-4.5", "1.125", "-2.375",
         "5.5", "-6.25", "7.125", "-8.375", "4.625", "-3.625", "6.75", "-0.625"]


def layout(members: tuple) -> tuple:
    """Return (size, align, offsets) of a struct with these members, in order."""
    off, align, offs = 0, 1, []
    for m in members:
        _, sz, al = TYPES[m]
        off = -(-off // al) * al
        offs.append(off)
        off += sz
        align = max(align, al)
    return -(-off // align) * align, align, offs


def constructed_shapes() -> dict:
    """For every struct size 1..40, systematically build up to four shapes.

    A struct containing an 8-byte member has alignment 8 (size must be a
    multiple of 8), a 4-byte member alignment 4, a short alignment 2; odd
    sizes therefore admit char-only structs.  For each size the shapes are:

      int   canonical integer shape (longs, else ints, else shorts, else chars)
      int2  same size from the next smaller member kind (more members)
      fp    floating-point members only (SSE eightbytes)
      mix   integer and floating members mixed (INTEGER+SSE classification)
    """
    out = {}
    for s in SIZES:
        shapes = []  # (tag, members)
        if s % 2 == 1:
            shapes.append(("int", ("c",) * s))
        elif s % 8 == 0:
            shapes.append(("int", ("l",) * (s // 8)))
            shapes.append(("int2", ("i",) * (s // 4)))
            shapes.append(("fp", ("d",) * (s // 8)))
            shapes.append(("mix", ("c", "f") + ("l",) * ((s - 8) // 8)))
        elif s % 4 == 0:
            shapes.append(("int", ("i",) * (s // 4)))
            shapes.append(("int2", ("s",) * (s // 2)))
            shapes.append(("fp", ("f",) * (s // 4)))
            if s >= 8:
                shapes.append(("mix", ("c", "f") + ("i",) * ((s - 8) // 4)))
        else:
            shapes.append(("int", ("s",) * (s // 2)))
            shapes.append(("int2", ("c",) * s))
        for tag, members in shapes:
            size, _, _ = layout(members)
            assert size == s, "shape %s for size %d actually lays out as %d" % (tag, s, size)
        out[s] = [(tag, members) + layout(members)[1:] for tag, members in shapes]
    return out


def make_assign(idx: int, letter: str) -> str:
    """Deterministic in-range member value from a non-negative seed."""
    if letter == "c":
        return "(char)((seed * 3 + %d) %% 101 - 50)" % (7 * idx + 1)
    if letter == "s":
        return "(short)((seed * 11 + %d) %% 1001 - 500)" % (101 * idx + 1)
    if letter == "i":
        return "(int)((seed * 37 + %d) %% 100001 - 50000)" % (1009 * idx + 1)
    if letter == "l":
        return "(long)((seed * 1000003L + %dL) %% 1000000007L - 500000000L)" % (10000019 * idx + 1)
    if letter == "f":
        return "(float)fpool[(seed + %d) %% %d]" % (idx, len(FPOOL))
    return "fpool[(seed + %d) %% %d]" % (idx, len(FPOOL))


def acc_expr(idx: int, letter: str) -> str:
    """Checksum contribution of member m<idx> of struct value v."""
    if letter in "csil":
        return "%d * (long)v.m%d" % ({"c": 1, "s": 2, "i": 3, "l": 4}[letter], idx)
    return "(long)(v.m%d * 8)" % idx


def emit_test(combo: tuple, size: int, align: int, tag: str) -> str:
    n = len(combo)
    has_fp = any(m in FP_KINDS for m in combo)
    feats = ["lang.decl.struct", "lang.func.definition", "lang.expr.call",
             "lang.func.struct-arg", "lang.func.struct-ret", "lang.func.many-args"]
    if size > 16:
        feats.append("lang.func.struct-ret-large")
    if has_fp:
        feats.append("lang.func.float-args")

    L = []
    L.append("// FEATURES: " + " ".join(feats))
    L.append("// EXIT: 0")
    L.append("// ORACLE: any")
    L.append("// abi stress: struct {%s} size %d align %d, %d member(s), tag %s" %
             (" ".join(TYPES[m][0] for m in combo), size, align, n, tag))
    L.append("// generated by gen.py -- do not edit by hand")
    L.append("#include <stdio.h>")
    L.append("#include <stddef.h>")
    L.append("#include <stdarg.h>")
    if has_fp:
        L.append("")
        L.append("static const double fpool[%d] = { %s };" % (len(FPOOL), ", ".join(FPOOL)))
    L.append("")
    L.append("struct S {")
    for i, m in enumerate(combo):
        L.append("    %s m%d;" % (TYPES[m][0], i))
    L.append("};")
    L.append("")

    L.append("static struct S make(int seed) {")
    L.append("    struct S r;")
    for i, m in enumerate(combo):
        L.append("    r.m%d = %s;" % (i, make_assign(i, m)))
    L.append("    return r;")
    L.append("}")
    L.append("")

    params = ["struct S v", "int p0", "int p1", "int p2", "int p3", "int p4", "int p5", "long p6"]
    if has_fp:
        params += ["float p7", "double p8"]
    L.append("static long consume(%s) {" % ", ".join(params))
    base = "p0 + 2 * p1 + 3 * p2 + 4 * p3 + 5 * p4 + 6 * p5 + 7 * p6"
    if has_fp:
        base += " + (long)(p7 * 8) + (long)(p8 * 8)"
    L.append("    long acc = %s;" % base)
    for i, m in enumerate(combo):
        L.append("    acc += %s;" % acc_expr(i, m))
    L.append("    return acc;")
    L.append("}")
    L.append("")

    L.append("static long var_read(int n, ...) {")
    L.append("    va_list ap;")
    L.append("    long acc = n;")
    L.append("    va_start(ap, n);")
    L.append("    struct S v = va_arg(ap, struct S);")
    for i, m in enumerate(combo):
        L.append("    acc += %s;" % acc_expr(i, m))
    L.append("    acc += va_arg(ap, int);")
    if has_fp:
        L.append("    acc += (long)(va_arg(ap, double) * 8);")
    L.append("    va_end(ap);")
    L.append("    return acc;")
    L.append("}")
    L.append("")

    L.append("int main(void) {")
    L.append("    struct S a = make(3);")
    L.append("    struct S b = make(7);")
    L.append("    struct S c = make(11);")
    L.append('    printf("size=%zu\\n", sizeof(struct S));')
    off_fmt = "off=" + " ".join(["%zu"] * n)
    off_args = ", ".join("offsetof(struct S, m%d)" % i for i in range(n))
    L.append('    printf("%s\\n", %s);' % (off_fmt, off_args))
    for inst in ("a", "b", "c"):
        fmts, args = [], []
        for i, m in enumerate(combo):
            if m in "csi":
                fmts.append("%d")
                args.append("(int)%s.m%d" % (inst, i))
            elif m == "l":
                fmts.append("%ld")
                args.append("%s.m%d" % (inst, i))
            else:
                fmts.append("%d")
                args.append("(int)(%s.m%d * 8)" % (inst, i))
        L.append('    printf("%s=%s\\n", %s);' % (inst, " ".join(fmts), ", ".join(args)))
    if has_fp:
        calls = ["consume(a, 1, 2, 3, 4, 5, 6, 7L, 1.5f, 2.25)",
                 "consume(b, -1, -2, -3, -4, -5, -6, -7L, -0.5f, -1.125)",
                 "consume(c, 8, 9, 10, 11, 12, 13, 14L, 0.75f, 3.0)"]
        vcalls = ["var_read(10, a, 20, 0.5)", "var_read(11, b, -21, -0.25)", "var_read(12, c, 30, 1.0)"]
    else:
        calls = ["consume(a, 1, 2, 3, 4, 5, 6, 7L)",
                 "consume(b, -1, -2, -3, -4, -5, -6, -7L)",
                 "consume(c, 8, 9, 10, 11, 12, 13, 14L)"]
        vcalls = ["var_read(10, a, 20)", "var_read(11, b, -21)", "var_read(12, c, 30)"]
    for call in calls:
        L.append('    printf("use=%ld\\n", ' + call + ");")
    for call in vcalls:
        L.append('    printf("var=%ld\\n", ' + call + ");")
    L.append("    return 0;")
    L.append("}")
    return "\n".join(L) + "\n"


def gen_expected(cpath: Path) -> str:
    """Compile with the validation oracle and return its stdout."""
    from validate_tests import ORT, oracle_cmd  # noqa: E402  (same command as the gate)
    from c23common import lean_toolchain_dir, run  # noqa: E402
    if lean_toolchain_dir() is None:
        sys.exit("no Lean toolchain found: cannot run the clang oracle")
    with tempfile.TemporaryDirectory() as tmp:
        out = str(Path(tmp) / "a.out")
        cmd = oracle_cmd("clang", [str(cpath)], out, "run", False)
        rc, so, se = run(cmd, cwd=str(cpath.parent), timeout=120)
        if rc != 0:
            sys.exit("oracle failed to compile %s:\n%s" % (cpath, (se or so)[-2000:]))
        rc, so, se = run([out], cwd=tmp, timeout=30)
        if rc != 0:
            sys.exit("oracle binary for %s exited %d:\n%s" % (cpath, rc, (se or so)[-1000:]))
        return so


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", default=str(HERE), help="output directory (default: this directory)")
    ap.add_argument("--shapes-only", action="store_true",
                    help="write the .c files without regenerating .expected files")
    a = ap.parse_args()
    outdir = Path(a.out)
    outdir.mkdir(parents=True, exist_ok=True)

    picked = constructed_shapes()
    for p in list(outdir.glob("sz*.c")) + list(outdir.glob("sz*.expected")):
        p.unlink()

    tests = []
    for size in SIZES:
        for tag, combo, align, offs in picked[size]:
            name = "sz%02d_%s" % (size, tag)
            (outdir / (name + ".c")).write_text(emit_test(combo, size, align, tag))
            tests.append((name, size, combo))
    print("wrote %d test sources" % len(tests))

    if not a.shapes_only:
        for name, size, combo in tests:
            (outdir / (name + ".expected")).write_text(gen_expected(outdir / (name + ".c")))
        print("wrote %d expected outputs" % len(tests))
    per_size = {s: len(picked[s]) for s in SIZES}
    missing = [s for s in SIZES if not per_size[s]]
    print("sizes covered: %d/40, tests per size: min %d, max %d" %
          (40 - len(missing), min(per_size.values()), max(per_size.values())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
