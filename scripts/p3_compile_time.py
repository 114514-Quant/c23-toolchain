#!/usr/bin/env python3
"""p3_compile_time.py — compile-time scaling gate (task PH3-OPT-CT).

The -O1/-O2 pipeline used to blow up super-linearly on functions with many
repeated statement blocks (k copies of an fenv/printf row, k call/ternary
rows, k switch cases): at k = 12 one function took 118 s at -O1 while -O0
stayed flat.  This gate compiles three synthetic shapes at k = 8/16/32 with
the child CPU time of each `c23cc` invocation measured via
resource.getrusage(RUSAGE_CHILDREN) and asserts

    t(k=32) / t(k=8) <= 8      and      t(k=32) <= 30 s

for every shape at -O1 and -O2.  -O0 is measured and recorded as a
reference point only (it must stay flat, but no hard gate is applied to it
beyond the k=32 wall so a pathological -O0 regression still shows up in the
report).

Exit status 0 = gate passed; 1 = at least one assertion failed.
"""

import resource
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CC = ROOT / ".lake" / "build" / "bin" / "c23cc"
WORK = ROOT / "build" / "p3-ct"

RATIO_LIMIT = 8.0          # t(k=32) / t(k=8)
ABS_LIMIT = 30.0           # seconds of child CPU time at k=32
KS = (8, 16, 32)
OPTS = ("-O0", "-O1", "-O2")   # -O0 is reference-only
GATED = ("-O1", "-O2")


def fenv_rows(k: int) -> str:
    rows = "\n".join(f'        printf("r{i}:"); ALL(d1, d2); printf("\\n");'
                     for i in range(k))
    return f'''#include <fenv.h>
#include <math.h>
#include <stdio.h>
#define T(e) do {{ feclearexcept(FE_ALL_EXCEPT); int r_ = (e); \\
                  printf(" %d%c", r_, fetestexcept(FE_INVALID) ? 'I' : '-'); }} while (0)
#define ALL(a, b) do {{ T(isgreater(a, b)); T(isgreaterequal(a, b)); T(isless(a, b)); \\
                       T(islessequal(a, b)); T(islessgreater(a, b)); T(isunordered(a, b)); }} while (0)
int main(void)
{{
    volatile double dn = NAN, d1 = 1.0, d2 = 2.0;
    for (int m = 0; m < 4; m++) {{
{rows}
    }}
    return 0;
}}
'''


def calls_ternaries(k: int) -> str:
    body = "\n".join(
        f'  s += f(s) ? g({i}, s) : h({i}, s); t[{i}] = s > {i} ? f(s) : g({i}, s);'
        for i in range(k))
    return f'''#include <stdio.h>
int f(int x) {{ return x * 3 + 1; }}
int g(int i, int x) {{ return x - i; }}
int h(int i, int x) {{ return x ^ (i + 7); }}
int main(void) {{
  int s = 0;
  int t[256];
{body}
  printf("%d %d\\n", s, t[0]);
  return 0;
}}
'''


def big_switch(k: int) -> str:
    cases = "\n".join(f'  case {i}: s += f({i}) ? {i} : -{i}; break;'
                      for i in range(k))
    return f'''#include <stdio.h>
int f(int x) {{ return x * 5 - 3; }}
int main(void)
{{
  int s = 0;
  for (int m = 0; m < 4; m++) {{
    switch (s % {max(k, 1)}) {{
{cases}
    default: s += m; break;
    }}
  }}
  printf("%d\\n", s);
  return 0;
}}
'''


SHAPES = {"fenv": fenv_rows, "calls": calls_ternaries, "switch": big_switch}


def child_cpu(cmd) -> float:
    """Run cmd, return the CPU seconds (user+sys) it consumed."""
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    if r.returncode != 0:
        raise RuntimeError(f"{cmd} failed rc={r.returncode}: "
                           f"{r.stderr[-400:] or r.stdout[-400:]}")
    return (after.ru_utime - before.ru_utime) + (after.ru_stime - before.ru_stime)


def main() -> int:
    if not CC.exists():
        print(f"c23cc not built at {CC}", file=sys.stderr)
        return 1
    WORK.mkdir(parents=True, exist_ok=True)

    results = {}   # (shape, opt, k) -> cpu seconds
    failures = []
    print(f"gate compile-time: t(k=32)/t(k=8) <= {RATIO_LIMIT:g}, "
          f"t(k=32) <= {ABS_LIMIT:g} s at {' and '.join(GATED)}")
    for shape, gen in SHAPES.items():
        for k in KS:
            src = WORK / f"{shape}{k}.c"
            src.write_text(gen(k))
            for opt in OPTS:
                out = WORK / f"{shape}{k}{opt}.o"
                t = child_cpu([CC, "--sysroot=" + str(ROOT / "build" / "sysroot"),
                               opt, "-c", src, "-o", out])
                results[(shape, opt, k)] = t
                print(f"  {shape:6s} {opt} k={k:2d}: {t:7.2f} s cpu")

    print()
    ok = True
    for shape in SHAPES:
        for opt in GATED:
            t8 = results[(shape, opt, 8)]
            t32 = results[(shape, opt, 32)]
            ratio = t32 / t8 if t8 > 0 else float("inf")
            line = (f"  {shape:6s} {opt}: t32/t8 = {ratio:5.2f} "
                    f"(limit {RATIO_LIMIT:g}), t32 = {t32:.2f} s "
                    f"(limit {ABS_LIMIT:g})")
            if ratio > RATIO_LIMIT or t32 > ABS_LIMIT:
                ok = False
                failures.append(f"{shape} {opt}: ratio={ratio:.2f} t32={t32:.2f}")
                print(line + "  FAIL")
            else:
                print(line + "  ok")

    # -O0 reference: recorded, only the absolute k=32 wall is checked so a
    # pathological -O0 blow-up is still visible in the report.
    for shape in SHAPES:
        t32 = results[(shape, "-O0", 32)]
        print(f"  {shape:6s} -O0 (reference): t32 = {t32:.2f} s cpu")
        if t32 > ABS_LIMIT:
            ok = False
            failures.append(f"{shape} -O0: t32={t32:.2f}")

    if not ok:
        print("gate compile-time: FAIL — " + "; ".join(failures))
        return 1
    print("gate compile-time: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
