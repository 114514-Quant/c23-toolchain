#!/usr/bin/env python3
"""PH2-FIX-VOLATILE acceptance check: the optimizer must keep every volatile access.

For each snippet below we compile with c23cc at -O1 and -O2, count the accesses
to each named object in the assembly (an object appearing as the *source*
operand of an instruction is a load; as the *destination* operand a store), and
compare against the expected counts.  A plain `mov` from `g(%rip)` is the
`atomicLoad` lowering, an `xchg`/`mov` into `g(%rip)` the `atomicStore` lowering
(see C23/CG/Atomic.lean), so the static instruction count is exactly the number
of volatile accesses the source text performs.

Exit status 0 = every expectation holds at every level; 1 = a mismatch (the
offending assembly is printed).
"""

import os
import re
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C23CC = os.environ.get("C23CC", os.path.join(REPO, ".lake", "build", "bin", "c23cc"))

# (name, source, {symbol: (expected loads, expected stores)})
SNIPPETS = [
    # Two reads of the same volatile object: neither may be merged or folded.
    ("two_loads",
     "volatile int g;\n"
     "int h(void) { int a = g; int b = g; return a + b; }\n",
     {"g": (2, 0)}),
    # Two identical volatile stores: both must stay (no dead-store elimination).
    ("two_stores",
     "volatile int e;\n"
     "void w(void) { e = 1; e = 1; }\n",
     {"e": (0, 2)}),
    # Read-modify-write is one read plus one write (never hoisted, never merged).
    ("compound_assign",
     "volatile int c;\n"
     "void inc(void) { c += 3; }\n",
     {"c": (1, 1)}),
    ("increment",
     "volatile int d;\n"
     "void pp(void) { d++; }\n",
     {"d": (1, 1)}),
    # A volatile local (here static so it has a symbol): reads must survive.
    ("local_volatile",
     "static volatile int x = 1;\n"
     "int f(void) { int a = x; int b = x; return a + b; }\n",
     {"x": (2, 0)}),
    # Volatile accesses inside straight-line code are not hoisted/merged away.
    ("three_loads",
     "volatile int l;\n"
     "int s3(void) { int s = l; s += l; s += l; return s; }\n",
     {"l": (3, 0)}),
    # Floating-point volatiles keep plain load/store but must not be merged.
    ("float_volatile",
     "volatile double fd = 1.0;\n"
     "double rd(void) { return fd + fd; }\n",
     {"fd": (2, 0)}),
    # Control: a plain object may be merged by GVN (which runs at -O2 only).
    ("plain_control",
     "int n;\n"
     "int rn(void) { int a = n; int b = n; return a + b; }\n",
     {"n": {"-O2": (1, 0)}}),
]

LEVELS = ["-O1", "-O2"]

# An access line: `opcode operand[, operand...]` where one operand is `SYM(%rip)`.
# `lea` takes an address, it does not access the object.
INST_RE = re.compile(r"^\s*(%[a-z0-9]+|[a-z][a-zA-Z0-9]*)\s+(.+)$")


def count_accesses(asm_text, sym):
    loads = stores = 0
    target = "%s(%%rip)" % sym
    for line in asm_text.splitlines():
        line = line.split("#", 1)[0].strip()
        if not line or line.endswith(":") or line.startswith("."):
            continue
        m = INST_RE.match(line)
        if not m:
            continue
        op = m.group(1).lower()
        if op in ("lea", "lea"):
            continue
        ops = [o.strip() for o in m.group(2).split(",")]
        if target not in ops:
            continue
        if ops[-1] == target:
            stores += 1
        else:
            loads += 1
    return loads, stores


def main():
    if not os.access(C23CC, os.X_OK):
        print("c23cc not found at %s (set C23CC)" % C23CC, file=sys.stderr)
        return 1
    failures = 0
    with tempfile.TemporaryDirectory() as td:
        for name, src, expects in SNIPPETS:  # noqa: E501
            for level in LEVELS:
                cpath = os.path.join(td, "%s.c" % name)
                spath = os.path.join(td, "%s.s" % name)
                with open(cpath, "w") as f:
                    f.write(src)
                r = subprocess.run(
                    [C23CC, level, "-S", "-o", spath, cpath],
                    capture_output=True, text=True)
                if r.returncode != 0:
                    print("FAIL %s %s: c23cc exited %d\n%s" %
                          (name, level, r.returncode, r.stderr))
                    failures += 1
                    continue
                with open(spath) as f:
                    asm_text = f.read()
                for sym, want in expects.items():
                    if isinstance(want, dict) and level not in want:
                        continue
                    want_l, want_s = want[level] if isinstance(want, dict) else want
                    got_l, got_s = count_accesses(asm_text, sym)
                    if (got_l, got_s) != (want_l, want_s):
                        print("FAIL %s %s: %s: expected loads=%d stores=%d, "
                              "got loads=%d stores=%d" %
                              (name, level, sym, want_l, want_s, got_l, got_s))
                        print("--- assembly ---")
                        print(asm_text)
                        failures += 1
                    else:
                        print("ok   %s %s: %s loads=%d stores=%d" %
                              (name, level, sym, got_l, got_s))
    if failures:
        print("volatile check: %d failure(s)" % failures)
        return 1
    print("volatile check: all %d snippet(s) x %d levels pass" %
          (len(SNIPPETS), len(LEVELS)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
