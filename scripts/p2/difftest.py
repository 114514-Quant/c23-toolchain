#!/usr/bin/env python3
"""Differential tester for the c23cc optimisation pipeline (phase 2, ELEC-500; PH2-TEST-OPT-DIFF).

Generates deterministic random C programs (seeded PRNG) that are undefined-behaviour-free by
construction and print one checksum line per kernel plus a final hash line, compiles each
program with c23cc at -O0/-O1/-O2, runs every build and compares stdout and exit status.
With --with-clang the bundled clang 15 (linked against tests/oracle_rt) runs the same program
as an independent oracle; disagreement with c23cc -O0 means a codegen/front-end bug even
before the optimiser runs.

  python3 scripts/p2/difftest.py                       # quick: 8 programs, c23cc -O0/-O1/-O2
  python3 scripts/p2/difftest.py --seed 100 --count 60 --with-clang
  python3 scripts/p2/difftest.py --count 50 --seed 1000 --freeze tests/c/p2/optdiff

Freeze mode keeps only programs whose c23cc -O0/-O1/-O2 and clang -O0/-O2 outputs all agree,
writes them as <dir>/optdiff_NNN_<profile>.c + .expected with a `// CFLAGS: -O2` metadata
header, and skips (but reports) mismatching programs: those are the -O1/-O2 miscompilation
findings to hand to the PH2-OPT-* tasks.

Why these programs stress an optimiser: loops with induction variables and loop-invariant
expressions (LICM / strength-reduction fodder), redundant and partially-redundant
computations (GVN/CSE), small call chains and bounded recursion (inlining), dead
computations (DCE), switch dispatch, struct copies by value and through pointers, and
mixed-width integer arithmetic (u8/u16/u32/u64, i32/i64 with bounds-checked div/mod). All
expressions are pure (side effects only as standalone statements), so the emitted
`d == 0u ? 1u : d` division guards may evaluate `d` twice without changing results.

UB-freedom argument, per construct:
* unsigned arithmetic (+ - *): defined modulo 2^N; / and % guarded nonzero; shift counts
  masked to the width.
* signed arithmetic: every operand is first reduced with `% C` (C <= 1000), so |value| < 1000
  and every intermediate stays below 2^30; divisors are guarded nonzero (INT_MIN/-1 is
  unreachable); no signed left shifts, right shifts only on values made non-negative.
* array/pointer indices are masked to the array bounds; pointer arithmetic stays inside one
  array; pointer differences are taken within the same array.
* no uninitialised reads, no type aliasing, one volatile read of `g_seed` in main.
* floating point: only exactly-representable operations (integer-valued operands, powers of
  two as scale factors, sums within the mantissa), so results are bit-identical at every
  optimisation level and on every x86-64 compiler; casts clamp before converting to int.

OWNER: kernel-verification.
"""

from __future__ import annotations

import argparse
import json
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from c23common import ROOT, c23cc_path, lean_toolchain_dir, run  # noqa: E402

PROFILES = ["uarith", "shiftbit", "condloop", "array", "struct", "ptr", "call",
            "floatops", "invariant", "mixed"]

# statement weights per profile; a tag missing from a profile is never drawn there
BASE_WEIGHTS = {"mix": 1.0, "xor": 0.7, "cond": 1.0, "forloop": 0.8, "whileloop": 0.5,
                "dowhile": 0.5, "switch": 0.8, "compound": 0.8, "u64": 0.6, "i32": 0.5,
                "i64": 0.3, "smallints": 0.5, "array": 0.6, "array2d": 0.3, "ptr": 0.5,
                "swap": 0.3, "table": 0.4, "call": 0.5, "rec": 0.3, "floatops": 0.5,
                "dead": 0.3, "invariant": 0.5}
PROFILE_UARITH = {"mix": 3, "xor": 2, "compound": 2.5, "i32": 2, "cond": 1, "forloop": 0.5,
                  "invariant": 1, "dead": 0.5}
PROFILE_SHIFTBIT = {"xor": 3, "mix": 2, "compound": 1.5, "u64": 1, "table": 1, "cond": 0.5}
PROFILE_CONDLOOP = {"cond": 3, "switch": 2.5, "forloop": 1.5, "whileloop": 1, "dowhile": 1,
                    "compound": 1, "mix": 1, "xor": 0.5, "dead": 1}
PROFILE_ARRAY = {"array": 3, "array2d": 2, "table": 2, "forloop": 1.5, "mix": 0.5,
                 "ptr": 0.5, "swap": 0.5}
PROFILE_STRUCT = {"struct": 3, "structarr": 1.5, "array": 0.5, "cond": 0.5, "mix": 0.5,
                  "forloop": 0.5, "swap": 0.5}
PROFILE_PTR = {"ptr": 3, "swap": 2, "array": 1.5, "compound": 0.5, "mix": 0.5, "table": 0.5}
PROFILE_CALL = {"call": 3, "rec": 2, "mix": 1, "cond": 0.5, "forloop": 0.5}
PROFILE_FLOATOPS = {"floatops": 3.5, "mix": 0.5, "cond": 0.5, "forloop": 0.5}
PROFILE_INVARIANT = {"invariant": 2.5, "forloop": 2, "whileloop": 2, "mix": 1.5,
                     "array": 1, "dead": 1, "cond": 0.5}
PROFILE_WEIGHTS = {
    "uarith": PROFILE_UARITH, "shiftbit": PROFILE_SHIFTBIT, "condloop": PROFILE_CONDLOOP,
    "array": PROFILE_ARRAY, "struct": PROFILE_STRUCT, "ptr": PROFILE_PTR,
    "call": PROFILE_CALL, "floatops": PROFILE_FLOATOPS, "invariant": PROFILE_INVARIANT,
    "mixed": BASE_WEIGHTS,
}

PROFILE_FEATURES = {
    "uarith": "lang.opt.o2 lang.opt.ssa",
    "shiftbit": "lang.opt.o2 lang.opt.ssa",
    "condloop": "lang.opt.o2 lang.opt.loop",
    "array": "lang.opt.o2 lang.opt.loop",
    "struct": "lang.opt.o2 lang.opt.ssa",
    "ptr": "lang.opt.o2",
    "call": "lang.opt.o2 lang.opt.inline",
    "floatops": "lang.opt.o2",
    "invariant": "lang.opt.o2 lang.opt.loop",
    "mixed": "lang.opt.o2",
}

# profiles whose first kernel takes a non-uniform parameter
KERNEL_KIND = {"struct": "struct", "ptr": "ptr"}

# statements allowed inside helper functions (no int param, no calls, no recursion)
HELPER_WEIGHTS = {"mix": 2, "xor": 1.5, "compound": 1, "cond": 1, "u64": 0.5, "i32": 1,
                  "smallints": 0.5, "table": 0.5, "swap": 0.5}


def wpick(rng, weights):
    tags = list(weights.keys())
    return rng.choices(tags, weights=[weights[t] for t in tags])[0]


class Gen:
    """Seeded generator for one self-contained, UB-free checksum program."""

    def __init__(self, rng: random.Random, profile: str):
        self.rng = rng
        self.profile = profile
        self.n = 0
        self.helpers: list = []      # helper function definition texts
        self.helper_names: list = []
        self.need_rec = False
        self.need_mkstruct = False
        self.struct_name = None
        self.struct_fields = []      # list of (type, name)
        self.struct_defs = []

    def nm(self, base: str) -> str:
        self.n += 1
        return "%s%d" % (base, self.n)

    # ----- expression generators (pure: no assignment / ++ / -- / calls) -
    def e_u32(self, d: int, env) -> str:
        r = self.rng
        if d <= 0 or r.random() < 0.4:
            if env and r.random() < 0.65:
                return "(%s)" % r.choice(env)
            return "%uu" % (r.randint(0, 255) if r.random() < 0.5 else r.getrandbits(32))
        op = r.choice(["+", "-", "*", "&", "|", "^", "/", "%", "<<", ">>"])
        if op in ("+", "-", "*", "&", "|", "^"):
            return "((%s) %s (%s))" % (self.e_u32(d - 1, env), op, self.e_u32(d - 1, env))
        if op in ("/", "%"):
            b = self.e_u32(d - 1, env)
            return "((%s) %s ((%s) == 0u ? 1u : (%s)))" % (self.e_u32(d - 1, env), op, b, b)
        return "((%s) %s ((%s) & 31u))" % (self.e_u32(d - 1, env), op, self.e_u32(d - 1, env))

    def e_i32(self, d: int, env, maxb: int):
        """Return (text, bound) with bound <= maxb; every intermediate |value| < 2^31."""
        maxb = max(1, min(maxb, 1 << 29))
        if d <= 0 or self.rng.random() < 0.4:
            if env and self.rng.random() < 0.5:
                n = self.rng.randint(2, min(1000, maxb + 1))
                return ("((%s) %% %d)" % (self.rng.choice(env), n), n - 1)
            v = self.rng.randint(-min(1000, maxb), min(1000, maxb))
            return (str(v), abs(v))
        op = self.rng.choice(["+", "-", "*", "/", "%", "cmp", "shr", "neg"])
        if op in ("+", "-"):
            a, ba = self.e_i32(d - 1, env, maxb)
            b, bb = self.e_i32(d - 1, env, maxb)
            t = "((%s) %s (%s))" % (a, op, b)
            bnd = ba + bb
            if bnd > maxb:
                t = "((%s) %% %d)" % (t, min(1000, maxb + 1))
                return (t, min(1000, maxb + 1) - 1)
            return (t, bnd)
        if op == "*":
            m = min(maxb, 1 << 15)
            a, ba = self.e_i32(d - 1, env, m)
            b, bb = self.e_i32(d - 1, env, m)
            t = "((%s) * (%s))" % (a, b)
            bnd = ba * bb
            if bnd > maxb:
                t = "((%s) %% %d)" % (t, min(1000, maxb + 1))
                return (t, min(1000, maxb + 1) - 1)
            return (t, bnd)
        if op == "/":
            a, ba = self.e_i32(d - 1, env, maxb)
            b = self.e_i32(d - 1, env, maxb)[0]
            return ("((%s) / (((%s) == 0) ? 1 : (%s)))" % (a, b, b), ba)
        if op == "%":
            a, ba = self.e_i32(d - 1, env, maxb)
            b, bb = self.e_i32(d - 1, env, maxb)
            return ("((%s) %% (((%s) == 0) ? 1 : (%s)))" % (a, b, b), min(ba, max(bb, 1)))
        if op == "cmp":
            a = self.e_i32(d - 1, env, maxb)[0]
            b = self.e_i32(d - 1, env, maxb)[0]
            o = self.rng.choice(["<", "<=", ">", ">=", "==", "!="])
            return ("((%s) %s (%s))" % (a, o, b), 1)
        if op == "shr":
            a, ba = self.e_i32(d - 1, env, maxb)
            k = self.rng.randint(0, 15)
            return ("((((%s) < 0) ? -(%s) : (%s)) >> %d)" % (a, a, a, k), ba)
        a, ba = self.e_i32(d - 1, env, maxb)
        return ("(-(%s))" % a, ba)

    def e_i32_text(self, env) -> str:
        t, _ = self.e_i32(2, env["i"], 900)
        return t

    def e_u32_small(self, env) -> str:
        """A u32 expression whose value is smallish (for float conversion)."""
        if self.rng.random() < 0.5 and env:
            return "(%s)" % self.rng.choice(env)
        return "%uu" % self.rng.randint(0, 4096)

    def e_f64(self, env) -> str:
        r = self.rng
        k = r.random()
        c = r.choice([0.125, 0.25, 0.5, 0.75, 1.5, 2.5])
        if k < 0.4:
            return "(double)(%s) * %s" % (self.e_u32_small(env), c)
        if k < 0.7:
            return "(double)(%s) / %s" % (self.e_u32_small(env),
                                          r.choice([2.0, 3.0, 4.0, 8.0]))
        return "(double)(%s %% 1000u) - %d.0" % (self.e_u32_small(env), r.randint(0, 500))

    def e_cond(self, env, d: int = 0) -> str:
        r = self.rng
        k = r.random()
        if k < 0.45:
            o = r.choice(["<", "<=", ">", ">=", "==", "!="])
            return "(%s %s %s)" % (self.e_u32(1, env["u"]), o, self.e_u32(1, env["u"]))
        if env["i"] and k < 0.7:
            a, _ = self.e_i32(1, env["i"], 500)
            b, _ = self.e_i32(1, env["i"], 500)
            o = r.choice(["<", "<=", ">", ">=", "==", "!="])
            return "(%s %s %s)" % (a, o, b)
        if k < 0.85 and d < 2:
            return "(%s && %s)" % (self.e_cond(env, d + 1), self.e_cond(env, d + 1))
        return "(%s < %s)" % (self.e_f64(env["u"]), self.e_f64(env["u"]))

    # ----- statements; each returns a list of lines -----------------------
    def st_mix(self, env):
        c = self.rng.choice([3, 5, 7, 31, 33, 1000003])
        k = self.rng.random()
        if k < 0.7:
            e = self.e_u32(2, env["u"])
            return ["  acc = acc * %du + (unsigned)(%s);" % (c, e)]
        if k < 0.85 and env["i"]:
            e = self.e_i32_text(env)
            return ["  acc += (unsigned)(%s);" % e]
        return ["  acc = acc * %du + (unsigned)((unsigned long long)acc * 0x9e3779b97f4a7c15uLL >> 32);"
                % c]

    def st_xor(self, env):
        return ["  acc ^= %s;" % self.e_u32(2, env["u"])]

    def st_cond(self, env):
        cnd = self.e_cond(env)
        t1 = self.e_u32(2, env["u"])
        t2 = self.e_u32(2, env["u"])
        if self.rng.random() < 0.5:
            return ["  if (%s) {" % cnd, "    acc = acc * 3u + (unsigned)(%s);" % t1,
                    "  } else {", "    acc ^= %s;" % t2, "  }"]
        return ["  if (%s) {" % cnd, "    acc ^= %s;" % t1,
                "  } else {", "    acc = acc * 5u + (unsigned)%s;" % t2, "  }"]

    def st_forloop(self, env):
        v = self.nm("i")
        n = self.rng.randint(1, 40)
        lines = ["  for (int %s = 0; %s < %d; %s++) {" % (v, v, n, v)]
        if self.rng.random() < 0.3:
            lines.append("    if (%s == %d) continue;" % (v, self.rng.randint(0, n - 1)))
        lines.append("    acc = acc * 17u + (unsigned)%s * 7u + (unsigned)(%s);"
                     % (v, self.e_u32(1, env["u"])))
        lines.append("  }")
        return lines

    def st_whileloop(self, env):
        v = self.nm("w")
        n = self.rng.randint(1, 12)
        return ["  int %s = %d;" % (v, n),
                "  while (%s > 0) {" % v,
                "    acc = acc * 13u + (unsigned)%s * 3u + (unsigned)(%s);"
                % (v, self.e_u32(1, env["u"])),
                "    %s -= %d;" % (v, self.rng.randint(1, 3)),
                "  }"]

    def st_dowhile(self, env):
        v = self.nm("d")
        n = self.rng.randint(1, 10)
        return ["  int %s = %d;" % (v, n),
                "  do {",
                "    acc ^= (unsigned)%s * 5u + (unsigned)(%s);" % (v, self.e_u32(1, env["u"])),
                "  } while (--%s > 0);" % v]

    def st_switch(self, env):
        out = ["  switch ((int)(acc % 6u)) {"]
        labels = self.rng.sample([0, 1, 2, 3, 4], self.rng.randint(3, 5))
        for lab in labels:
            out.append("  case %d:" % lab)
            out.append("    " + self.small_body(env))
            out.append("    break;")
        out.append("  default:")
        out.append("    " + self.small_body(env))
        out.append("  }")
        return out

    def small_body(self, env) -> str:
        r = self.rng
        k = r.random()
        if k < 0.4:
            return "acc = acc * %du + (unsigned)(%s);" % (r.choice([3, 5, 7, 13]),
                                                          self.e_u32(1, env["u"]))
        if k < 0.7:
            return "acc ^= (unsigned)(%s);" % self.e_u32(1, env["u"])
        return "acc = (acc >> 3) ^ (unsigned)(%s);" % self.e_u32(1, env["u"])

    def st_compound(self, env):
        op = self.rng.choice(["<<=", ">>=", "+=", "-=", "*=", "^=", "|=", "&=", "/=", "%="])
        e = self.e_u32(2, env["u"])
        if op in ("<<=", ">>="):
            return ["  acc %s ((%s) & 7u);" % (op, e)]
        if op in ("/=", "%="):
            return ["  acc %s (((%s) & 0xffffu) | 1u);" % (op, e)]
        return ["  acc %s (%s);" % (op, e)]

    def st_u64(self, env):
        v = self.nm("m")
        e = self.e_u32(2, env["u"])
        return [
            "  unsigned long long %s = (unsigned long long)%s * 0x9e3779b97f4a7c15uLL + (unsigned long long)%s;" % (v, env["u"][0], env["u"][1]),
            "  %s = %s ^ (%s >> 31);" % (v, v, v),
            "  %s += (unsigned long long)(%s) * 0x100000001b3uLL;" % (v, e),
            "  acc ^= (unsigned)(%s >> 32) ^ (unsigned)%s;" % (v, v),
            "  acc += (unsigned)(%s & 0xffffu);" % v]

    def st_i32(self, env):
        v = self.nm("s")
        e1 = self.e_i32_text(env)
        e2 = self.e_i32_text(env)
        base = "(%s %% 1000)" % env["i"][0] if env["i"] else "777"
        return ["  int %s = %s - (%s);" % (v, base, e1),
                "  %s = %s * 3 + (%s);" % (v, v, e2),
                "  acc += (unsigned)%s * 7u;" % v,
                "  acc ^= (unsigned)%s;" % v]

    def st_i64(self, env):
        v = self.nm("l")
        e1 = self.e_i32_text(env)
        e2 = self.e_i32_text(env)
        base = "(long long)(%s %% 1000)" % env["i"][0] if env["i"] else "777LL"
        return ["  long long %s = %s - (long long)(%s);" % (v, base, e1),
                "  %s = %s * 3LL + (long long)(%s) * 7LL;" % (v, v, e2),
                "  acc += (unsigned)(%s %% 1000LL);" % v,
                "  acc ^= (unsigned)(((unsigned long long)%s) >> 8);" % v]

    def st_smallints(self, env):
        kind = self.rng.random()
        if kind < 0.4:
            v = self.nm("uc")
            return ["  unsigned char %s = (unsigned char)(acc >> 24);" % v,
                    "  %s = (unsigned char)(%s * 7u + (unsigned char)%s);"
                    % (v, v, self.e_u32(1, env["u"])),
                    "  acc += (unsigned)%s;" % v]
        if kind < 0.7:
            v = self.nm("us")
            return ["  unsigned short %s = (unsigned short)acc;" % v,
                    "  %s = (unsigned short)(%s * 13u + (unsigned short)(t >> 3));" % (v, v),
                    "  acc += (unsigned)%s * 3u;" % v]
        v = self.nm("sh")
        base = "(%s %% 300)" % env["i"][0] if env["i"] else "150"
        return ["  short %s = (short)(%s);" % (v, base),
                "  %s = (short)((int)%s * 3 + (%s));" % (v, v, self.e_i32_text(env)),
                "  acc += (unsigned)%s;" % v]

    def st_floatops(self, env):
        d1 = self.nm("d")
        d2 = self.nm("d")
        bt = self.nm("bt")
        fl = self.nm("f")
        u0 = env["u"][0]
        u1 = env["u"][1]
        return [
            "  double %s = (double)(%s %% 65535u) * 0.25 + (double)(%s & 0xffu) * 0.5;" % (d1, u0, env["u"][3]),
            "  acc ^= (unsigned)(int)%s;" % d1,
            "  double %s = (double)(acc & 0xffffu) * 0.5 + (double)(%s & 0x1fu) * 0.03125;" % (d2, env["u"][3]),
            "  unsigned long long %s;" % bt,
            "  memcpy(&%s, &%s, sizeof %s);" % (bt, d2, d2),
            "  acc ^= (unsigned)%s ^ (unsigned)(%s >> 32);" % (bt, bt),
            "  float %s = (float)(int)(%s %% 1048575u) * 0.5f + (float)(%s & 0x3ffu) * 0.25f;" % (fl, u1, env["u"][3]),
            "  %s = %s * 2.0f - (float)(c %% 1000);" % (fl, fl),
            "  if (%s < 0.0f) %s = -%s;" % (fl, fl, fl),
            "  acc ^= (unsigned)(int)(%s * 0.0625f);" % fl]

    def st_array(self, env):
        v = self.nm("ar")
        n = self.rng.randint(4, 8)
        vals = [self.rng.randint(0, 255) for _ in range(n)]
        lines = ["  unsigned %s[%d] = {%s};" % (v, n, ", ".join("%uu" % x for x in vals))]
        lines.append("  for (int q = 0; q < %d; q++) {" % n)
        lines.append("    acc = acc * 7u + %s[q] + (unsigned)(%s);" % (v, self.e_u32(1, env["u"])))
        lines.append("    %s[q] = %s[q] * 3u + (unsigned)q;" % (v, v))
        lines.append("  }")
        return lines

    def st_array2d(self, env):
        v = self.nm("g")
        return ["  unsigned %s[3][4];" % v,
                "  for (int q = 0; q < 3; q++)",
                "    for (int p = 0; p < 4; p++)",
                "      %s[q][p] = (unsigned)(q * 4 + p) * 3u + (unsigned)(%s);"
                % (v, self.e_u32(1, env["u"])),
                "  for (int q = 0; q < 3; q++)",
                "    for (int p = 0; p < 4; p++)",
                "      acc ^= %s[q][p] + %s[(p + 1) %% 3][q %% 4];" % (v, v)]

    def st_ptr(self, env):
        v = self.nm("pb")
        n = self.rng.randint(4, 8)
        return ["  { unsigned %s[%d];" % (v, n),
                "    for (int q = 0; q < %d; q++) %s[q] = acc * 3u + (unsigned)q + 1u;" % (n, v),
                "    unsigned *p = %s;" % v,
                "    for (int q = 0; q < %d; q++) {" % n,
                "      *p = *p + (unsigned)(%s) + (unsigned)q;" % self.e_u32(1, env["u"]),
                "      acc ^= *p * 3u;",
                "      p++;",
                "    }",
                "    acc += (unsigned)(p - %s);" % v,
                "    { unsigned *r = %s + %d - 1;" % (v, n),
                "      *r ^= acc;",
                "      acc += *r;",
                "      acc += (unsigned)(r - (%s + 1));" % v,
                "    }",
                "  }"]

    def st_swap(self, env):
        x = self.nm("x")
        y = self.nm("y")
        return ["  unsigned %s = acc ^ (unsigned)(%s);" % (x, self.e_u32(1, env["u"])),
                "  unsigned %s = t * 5u + 1u;" % y,
                "  { unsigned tmp = %s; %s = %s; %s = tmp; }" % (x, x, y, y),
                "  acc ^= %s + %s;" % (x, y)]

    def st_table(self, env):
        v = self.nm("tb")
        n = self.rng.randint(4, 8)
        vals = [self.rng.getrandbits(32) for _ in range(n)]
        return ["  static const unsigned %s[%d] = {%s};"
                % (v, n, ", ".join("%uu" % (x & 0xffffffff) for x in vals)),
                "  acc += %s[acc %% %du];" % (v, n)]

    def st_call(self, env):
        if not self.helper_names:
            self.gen_helpers()
        h = self.rng.choice(self.helper_names)
        return ["  acc = acc * 3u + %s((unsigned)(%s), (unsigned)(%s));"
                % (h, self.e_u32(1, env["u"]), self.e_u32(1, env["u"]))]

    def st_rec(self, env):
        self.need_rec = True
        n = self.rng.randint(1, 12)
        return ["  acc = rec0((acc & 7u) + %du, acc * 3u + (unsigned)(%s));"
                % (n, self.e_u32(1, env["u"]))]

    def st_dead(self, env):
        v = self.nm("dd")
        return ["  unsigned %s = (unsigned)(%s);" % (v, self.e_u32(2, env["u"])),
                "  %s = %s * 7u + (unsigned)(%s);" % (v, v, self.e_u32(1, env["u"])),
                "  if (%s == 0xdeadbeefu) { acc += %s; }" % (v, v)]

    def st_invariant(self, env):
        c0 = self.nm("c0")
        s2 = self.nm("s2")
        e = self.e_u32(2, env["u"])
        n = self.rng.randint(3, 15)
        return ["  { unsigned %s = (unsigned)(%s);" % (c0, e),
                "    unsigned %s = 0u;" % s2,
                "    for (int q = 0; q < %d; q++) {" % n,
                "      %s += %s * (unsigned)(q + 1) + (unsigned)(%s);" % (s2, c0, self.e_u32(1, env["u"])),
                "  }",
                "    acc ^= %s + %s;" % (s2, c0),
                "  }"]

    # ----- program pieces -------------------------------------------------
    def gen_helpers(self):
        if self.helper_names:
            return
        for i in range(self.rng.randint(2, 3)):
            hname = "h%d" % i
            body = ["static unsigned %s(unsigned x, unsigned y) {" % hname,
                    "  unsigned acc = x * 3u + 1u;",
                    "  unsigned t = y ^ 0x5bd1e995u;"]
            env = {"u": ["x", "y", "acc", "t"], "i": []}
            for _ in range(self.rng.randint(2, 4)):
                body += getattr(self, "st_" + wpick(self.rng, HELPER_WEIGHTS))(env)
            body += ["  return acc ^ t;", "}"]
            self.helper_names.append(hname)
            self.helpers.append("\n".join(body))

    def ensure_struct(self) -> str:
        """Define (once) the value-passed struct used by struct kernels; return its name."""
        if self.struct_name is None:
            self.struct_name = "S%d" % (self.n + 1)
            self.n += 1
            self.struct_fields = [("unsigned", "f0"), ("int", "f1"),
                                  ("unsigned", "f2"), ("long long", "f3")]
            self.struct_defs = [
                "struct %s { unsigned f0; int f1; unsigned f2; long long f3; };" % self.struct_name]
        return self.struct_name

    def gen_mkstruct_needed(self) -> bool:
        return self.need_mkstruct

    def gen_mkstruct(self) -> str:
        name = self.struct_name
        return "\n".join([
            "static struct %s mkS0(unsigned x, int y) {" % name,
            "  struct %s s;" % name,
            "  s.f0 = x * 3u + 1u;",
            "  s.f1 = (y % 251) - 125;",
            "  s.f2 = x ^ 0x5bd1e995u;",
            "  s.f3 = (long long)x * 7LL + (long long)y * 11LL;",
            "  return s;",
            "}"])

    def st_struct(self, env):
        sn = self.ensure_struct()
        v = self.nm("sv")
        return ["  struct %s %s;" % (sn, v),
                "  %s.f0 = acc * 3u + (unsigned)(%s);" % (v, self.e_u32(1, env["u"])),
                "  %s.f1 = (int)(t & 31u) - 16;" % v,
                "  %s.f2 = t ^ 0x9e3779b9u;" % v,
                "  %s.f3 = (long long)acc + (long long)(%s);" % (v, self.e_u32(1, env["u"])),
                "  acc += (unsigned)%s.f0 ^ (unsigned)%s.f1 ^ (unsigned)%s.f2;" % (v, v, v),
                "  acc += (unsigned)%s.f3;" % v]

    def st_structarr(self, env):
        """A local array of structs, copied and summed — struct-ABI fodder."""
        sn = self.ensure_struct()
        arr = self.nm("sa")
        cpy = self.nm("sb")
        lines = ["  struct %s %s[4], %s;" % (sn, arr, cpy),
                 "  for (int q = 0; q < 4; q++) {",
                 "    %s[q].f0 = acc + (unsigned)q * 3u;" % arr,
                 "    %s[q].f1 = (int)(t & 63u) - q;" % arr,
                 "    %s[q].f2 = t ^ ((unsigned)q * 7u);" % arr,
                 "    %s[q].f3 = (long long)acc + q;" % arr,
                 "  }",
                 "  for (int q = 0; q < 4; q++) {",
                 "    %s = %s[q];" % (cpy, arr),
                 "    %s.f0 = %s.f0 * 3u + (unsigned)(%s);" % (cpy, cpy, self.e_u32(1, env["u"])),
                 "    acc += %s.f0 ^ (unsigned)%s.f1 ^ (unsigned)%s.f2;" % (cpy, cpy, cpy),
                 "    acc += (unsigned)%s.f3;" % cpy,
                 "    %s[q] = %s;" % (arr, cpy),
                 "  }"]
        return lines

    def gen_rec(self) -> str:
        if not self.need_rec:
            return ""
        self.need_rec = False
        return "\n".join(["static unsigned rec0(unsigned n, unsigned acc) {",
                          "  if (n == 0u) { return acc ^ 0x5bd1e995u; }",
                          "  return rec0(n - 1u, acc * 3u + n);",
                          "}"])

    def gen_kernel(self, kname: str, kind: str) -> str:
        weights = PROFILE_WEIGHTS[self.profile]
        if kind == "struct":
            sn = self.ensure_struct()
            self.need_mkstruct = True
            sig = "static unsigned long long %s(struct %s s, unsigned a, unsigned b, int c)" % (kname, sn)
            head = ["  unsigned acc = a ^ (unsigned)s.f0;",
                    "  unsigned t = b * 3u + (unsigned)s.f1 + (unsigned)c;"]
        elif kind == "ptr":
            sig = "static unsigned long long %s(unsigned *buf, unsigned a, unsigned b, int c)" % kname
            head = ["  unsigned acc = a;",
                    "  unsigned t = b ^ 0x5bd1e995u;",
                    "  buf[acc & 15u] = acc * 3u + t;",
                    "  acc += buf[(t >> 2) & 15u];",
                    "  { unsigned *p = buf + ((t >> 1) & 15u);",
                    "    *p ^= acc;",
                    "    acc += (unsigned)(p - buf); }"]
        else:
            sig = "static unsigned long long %s(unsigned a, unsigned b, int c)" % kname
            head = ["  unsigned acc = a;", "  unsigned t = b ^ 0x5bd1e995u;"]
        body = [sig, "{"] + head
        env = {"u": ["a", "b", "acc", "t"], "i": ["c"]}
        for _ in range(self.rng.randint(4, 8)):
            body += getattr(self, "st_" + wpick(self.rng, weights))(env)
        body += ["  return ((unsigned long long)acc << 32) | (unsigned long long)t;", "}"]
        return "\n".join(body)

    def gen_main(self, kinds) -> str:
        lines = ["int main(void) {", "  unsigned s = g_seed;"]
        if any(k == "ptr" for k in kinds):
            lines += ["  unsigned buf0[16];",
                      "  for (int pj = 0; pj < 16; pj++) buf0[pj] = (unsigned)(pj * 3u) + 7u;"]
        j = 0
        for i in range(len(kinds)):
            kind = kinds[i]
            for _ in range(2):
                u1 = arg_u(j)
                u2 = arg_u(j + 1)
                ai = arg_i(j)
                if kind == "struct":
                    lines.append("  emit(k%d(mkS0(%s, %s), %s, %s, %s));"
                                 % (i, u1, ai, u2, arg_u(j + 2), arg_i(j + 1)))
                    j += 4
                elif kind == "ptr":
                    lines.append("  emit(k%d(buf0, %s, %s, %s));" % (i, u1, u2, ai))
                    j += 1
                else:
                    lines.append("  emit(k%d(%s, %s, %s));" % (i, u1, u2, ai))
                    j += 1
        lines += ['  printf("H %llx\\n", (unsigned long long)g_hash);', "  return 0;", "}"]
        return "\n".join(lines)


ARG_U_FORMS = ["(s ^ 0x9e3779b9u)", "(s * 3u + 1u)", "(s / 7u + 11u)", "(s >> 3)",
               "((s & 0xffffu) * 2u + 1u)", "(s + 0x9e37u)", "(~s + 5u)", "(s - 5u)"]


def arg_u(k: int) -> str:
    return ARG_U_FORMS[k % len(ARG_U_FORMS)]


def arg_i(k: int) -> str:
    return ["(int)(s % 1000u) - 500", "(int)((s >> 4) & 1023u)"][k % 2]


def generate_program(seed: int, profile: str) -> str:
    """Return the C source of one deterministic, UB-free checksum program."""
    rng = random.Random(seed)
    g = Gen(rng, profile)
    weights = PROFILE_WEIGHTS[profile]
    if "call" in weights or "rec" in weights:
        g.gen_helpers()
    n_k = rng.randint(2, 4)
    kinds = []
    for i in range(n_k):
        if i == 0 and profile in KERNEL_KIND:
            kinds.append(KERNEL_KIND[profile])
        elif i == 0 and profile == "mixed":
            kinds.append(rng.choice(["struct", "ptr", "std"]))
        else:
            kinds.append("std")
    kernels = [g.gen_kernel("k%d" % i, kinds[i]) for i in range(n_k)]
    main = g.gen_main(kinds)
    out = ["#include <stdio.h>", "#include <string.h>", "",
           "static unsigned long long g_hash = 0xcbf29ce484222325uLL;",
           "static volatile unsigned g_seed = %du;" % seed, "",
           "static void emit(unsigned long long x) {",
           "  g_hash = (g_hash ^ x) * 0x100000001b3uLL;",
           '  printf("K %llx\\n", (unsigned long long)x);', "}", ""]
    if g.struct_defs:
        out += g.struct_defs + [""]
    if g.gen_mkstruct_needed():
        out += [g.gen_mkstruct(), ""]
    for h in g.helpers:
        out += [h, ""]
    rec = g.gen_rec()
    if rec:
        out += [rec, ""]
    for k in kernels:
        out += [k, ""]
    out.append(main)
    return "\n".join(out) + "\n"


# ----- differential runner -----------------------------------------------

def build_c23cc(src: str, out: str, flag: str):
    cmd = [str(c23cc_path()), "--sysroot=" + str(ROOT / "build" / "sysroot"), src, "-o", out, flag]
    return run(cmd, timeout=900)


def build_clang(src: str, out: str, flag: str):
    tc = lean_toolchain_dir()
    ort = ROOT / "tests" / "oracle_rt"
    cmd = [str(tc / "bin" / "clang"), "-std=c2x", "-nostdinc", "-isystem", str(ort / "include"),
           "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-w",
           "-static", "-nostdlib", "-fuse-ld=lld", "--ld-path=" + str(tc / "bin" / "ld.lld"),
           src, str(ort / "rt.c"), "-o", out, flag]
    return run(cmd, timeout=900)


def run_exe(path: str, pad: int = 0):
    """Run one binary. `pad` grows the environment, which changes the initial
    stack garbage: a program reading uninitialised objects becomes
    nondeterministic across pads, which is how generator UB is detected."""
    env = dict(os.environ)
    if pad:
        env["UBPAD"] = "x" * (1024 + pad * 7919 % 4096)
    try:
        p = subprocess.run([path], capture_output=True, text=True, timeout=60, env=env)
        return p.returncode, p.stdout
    except subprocess.TimeoutExpired:
        return 124, ""


def check_program(text: str, with_clang: bool, workdir: Path, levels=("0", "1", "2")):
    src = workdir / "t.c"
    src.write_text(text)
    results = {}
    for lvl in levels:
        out = str(workdir / ("c23_O" + lvl))
        rc, so, se = build_c23cc(str(src), out, "-O" + lvl)
        if rc != 0:
            return {"status": "compile_error", "where": "c23cc -O" + lvl,
                    "detail": (se or so)[-2000:]}
        rc, so2 = run_exe(out)
        if rc == 124:
            return {"status": "timeout", "where": "c23cc -O" + lvl}
        results["c23cc-O" + lvl] = (rc, so2)
        # second run with a different environment padding: a program that
        # reads uninitialised objects is nondeterministic across pads, which
        # flags generator UB (not a compiler bug) as "unstable".
        rc3, so3 = run_exe(out, pad=1)
        if rc3 != rc or so3 != so2:
            return {"status": "unstable", "where": "c23cc -O" + lvl}
    if with_clang:
        for lvl in ("0", "2"):
            out = str(workdir / ("clang_O" + lvl))
            rc, so, se = build_clang(str(src), out, "-O" + lvl)
            if rc != 0:
                return {"status": "clang_error", "where": "clang -O" + lvl,
                        "detail": (se or so)[-2000:]}
            rc, so2 = run_exe(out)
            if rc == 124:
                return {"status": "timeout", "where": "clang -O" + lvl}
            results["clang-O" + lvl] = (rc, so2)
    vals = set(results.values())
    if len(vals) == 1:
        return {"status": "agree", "output": next(iter(vals))[1]}
    return {"status": "diverge", "results": results}


def cmd_run(args, levels) -> int:
    profiles = [args.profile] if args.profile else PROFILES
    counts = {}
    diverge = []
    savedir = Path(args.save_fails) if args.save_fails else None
    if savedir:
        savedir.mkdir(parents=True, exist_ok=True)
    for i in range(args.count):
        seed = args.seed + i
        profile = profiles[i % len(profiles)]
        text = generate_program(seed, profile)
        with tempfile.TemporaryDirectory() as tmp:
            res = check_program(text, args.with_clang, Path(tmp), levels)
        counts[res["status"]] = counts.get(res["status"], 0) + 1
        if res["status"] != "agree":
            diverge.append((seed, profile, res))
            if savedir:
                (savedir / ("fail_%d_%s.c" % (seed, profile))).write_text(text)
    print("SUMMARY " + json.dumps({"total": args.count, "counts": counts}))
    for seed, profile, res in diverge:
        print("DIVERGE seed=%d profile=%s %s" % (seed, profile, res.get("where", "")))
        if "results" in res:
            for k in sorted(res["results"]):
                rc, so = res["results"][k]
                print("  %-12s rc=%d out=%r" % (k, rc, so[:200]))
        elif res.get("detail"):
            print("  %s" % res["detail"][-800:])
    return 1 if diverge else 0


def cmd_freeze(args, levels) -> int:
    outdir = Path(args.freeze)
    if not outdir.is_absolute():
        outdir = ROOT / outdir
    outdir.mkdir(parents=True, exist_ok=True)
    profiles = [args.profile] if args.profile else PROFILES
    written = 0
    seed = args.seed
    diverge = []
    errors = []
    while written < args.count and seed < args.seed + args.max_tries:
        profile = profiles[(seed - args.seed) % len(profiles)]
        text = generate_program(seed, profile)
        with tempfile.TemporaryDirectory() as tmp:
            res = check_program(text, args.with_clang, Path(tmp), levels)
        if res["status"] == "agree":
            name = "optdiff_%03d_%s" % (written + 1, profile)
            header = ("// generated by scripts/p2/difftest.py -- seed %d profile %s\n"
                      "// CFLAGS: -O2\n"
                      "// ORACLE: any\n"
                      "// FEATURES: %s\n"
                      "// MODE: run\n" % (seed, profile, PROFILE_FEATURES[profile]))
            (outdir / (name + ".c")).write_text(header + text)
            (outdir / (name + ".expected")).write_text(res["output"])
            written += 1
        elif res["status"] == "diverge":
            diverge.append((seed, profile, res))
        else:
            errors.append((seed, profile, res))
        seed += 1
    print("SUMMARY " + json.dumps({"written": written, "diverge": len(diverge),
                                   "errors": len(errors), "dir": str(outdir)}))
    for d in diverge:
        print("DIVERGE seed=%d profile=%s %s" % (d[0], d[1], d[2].get("where", "")))
    return 0 if written >= args.count else 1


def main() -> int:
    ap = argparse.ArgumentParser(description="c23cc optimisation differential tester")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--count", type=int, default=8)
    ap.add_argument("--profile", default="")
    ap.add_argument("--levels", default="0,1,2")
    ap.add_argument("--with-clang", action="store_true")
    ap.add_argument("--freeze", default="")
    ap.add_argument("--max-tries", type=int, default=400)
    ap.add_argument("--save-fails", default="")
    a = ap.parse_args()
    levels = tuple(x for x in a.levels.split(",") if x)
    if a.freeze:
        return cmd_freeze(a, levels)
    return cmd_run(a, levels)


if __name__ == "__main__":
    sys.exit(main())
