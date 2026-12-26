#!/usr/bin/env python3
"""Generate .expected files for the ORACLE: none _BitInt tests (N > 128).

clang on x86_64 rounds _BitInt(N>64) storage to a power-of-two limb count, so
tests wider than 128 bits cannot be cross-checked against the clang oracle.
Instead each such test carries its expected output as Python expressions:

  // env: NAME = <python expr>   big-int environment, evaluated in order
  // gen: <python expr>          one stdout line, evaluated in order

Helpers available to ENV/GEN expressions (arbitrary-precision ints):
  hexlimbs(v, n)  " %016x"-joined little-endian 64-bit limbs of v (two's
                  complement for negative v) -- matches `pl(tag, &v, n)` in C
  d(v)            v truncated to signed 64 bits, decimal   (C: (long long)v)
  u(v)            v truncated to unsigned 64 bits, decimal (C: (unsigned long long)v)
  cdiv(a, b)      C division (truncate toward zero)
  cmod(a, b)      C remainder (sign of the dividend)

Usage: tests/c/p3/bitint/gen_expected.py [dir]   (default: this directory)
"""
import sys
from pathlib import Path

MASK64 = (1 << 64) - 1


def pyfmt(s):
    """Translate C printf specifiers used in GEN strings to Python ones."""
    return s.replace("%ll", "%").replace("%zu", "%d")


def hexlimbs(v, n):
    return "".join(" %016x" % ((v >> (64 * i)) & MASK64) for i in range(n))


def d(v):
    v &= MASK64
    if v >= 1 << 63:
        v -= 1 << 64
    return v


def u(v):
    return v & MASK64


def cdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


def cmod(a, b):
    return a - cdiv(a, b) * b


def main() -> int:
    here = Path(__file__).resolve().parent
    target = (here / sys.argv[1]).resolve() if len(sys.argv) > 1 else here
    if not target.is_dir():
        print(f"not a directory: {target}", file=sys.stderr)
        return 2
    env = {"hexlimbs": hexlimbs, "d": d, "u": u, "cdiv": cdiv, "cmod": cmod}
    nfiles = 0
    for path in sorted(target.glob("*.c")):
        text = path.read_text(errors="replace")
        if "// ORACLE: none" not in text or "// MODE: run" not in text:
            continue
        local: dict = {}
        lines = []
        for raw in text.splitlines():
            s = raw.strip()
            if s.startswith("// env:"):
                exec(s[len("// env:"):].strip(), env, local)
            elif s.startswith("// gen:"):
                expr = pyfmt(s[len("// gen:"):].strip())
                lines.append(str(eval(expr, env, local)))
        out = path.with_suffix(".expected")
        out.write_text("".join(l + "\n" for l in lines))
        print(f"{out.name}: {len(lines)} lines")
        nfiles += 1
    print(f"{nfiles} file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
